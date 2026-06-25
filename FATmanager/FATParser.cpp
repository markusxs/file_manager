#include "FATParser.h"

#include <QMessageBox>
#include <QStringList>

FatEntry *FATParser::fat_prep()
{
	if (!is_path_set)
		return createEmptyRoot();

	if (disk.isOpen())
	{
		disk.close();
	}

	if (!disk.open(QIODevice::ReadOnly))
	{
		emit errorOccurred(FatError::ReadError);
		return createEmptyRoot();
	}

	if (disk.read(reinterpret_cast< char * >(&bootSector), sizeof(BootSector)) != sizeof(BootSector))
	{
		emit errorOccurred(FatError::ReadError);
		return createEmptyRoot();
	}

	isFAT32 = (bootSector.FATSz16 == 0 && bootSector.FATSz32 != 0);

	if (isFAT32)
	{
		FAT1_offset = bootSector.RsvdSecCnt;
		FAT2_offset = FAT1_offset + bootSector.FATSz32;
		data_offset = (bootSector.RsvdSecCnt + bootSector.NumFATs * bootSector.FATSz32) * bootSector.BytsPerSec;
		root_cluster = bootSector.RootClus;
	}
	else
	{
		FAT1_offset = bootSector.BytsPerSec * bootSector.RsvdSecCnt;
		FAT2_offset = FAT1_offset + bootSector.FATSz16 * bootSector.BytsPerSec;
		root_offset = FAT2_offset + bootSector.FATSz16 * bootSector.BytsPerSec;
		data_offset = root_offset + 32 * bootSector.RootEntCnt;
	}

	FatEntry *ROOT = FatParseDirectory(isFAT32 ? root_cluster : 0, nullptr);

	return ROOT;
}

QByteArray FATParser::readCluster(uint32_t cluster)
{
	int clusterSize = bootSector.SecPerClus * bootSector.BytsPerSec;
	int clusterOffset = data_offset + (cluster - 2) * clusterSize;
	if (!disk.seek(clusterOffset))
	{
		emit errorOccurred(FatError::InvalidFile);
		return QByteArray();
	}
	return disk.read(clusterSize);
}

uint32_t FATParser::getNextCluster(uint32_t cluster)
{
	qint64 fatOffset = FAT1_offset + cluster * (isFAT32 ? 4 : 2);

	if (!disk.seek(fatOffset))
	{
		emit errorOccurred(FatError::InvalidFile);
		return 0xFFFFFFFF;
	}

	uint32_t nextCluster = 0;

	if (isFAT32)
	{
		QByteArray buffer = disk.read(4);
		if (buffer.size() != 4)
		{
			emit errorOccurred(FatError::InvalidFile);
			return 0xFFFFFFFF;
		}
		nextCluster = *reinterpret_cast< const uint32_t * >(buffer.constData()) & 0x0FFFFFFF;
	}
	else
	{
		QByteArray buffer = disk.read(2);
		if (buffer.size() != 2)
		{
			emit errorOccurred(FatError::InvalidFile);
			return 0xFFFF;
		}
		nextCluster = *reinterpret_cast< const uint16_t * >(buffer.constData());
	}

	return nextCluster;
}

QByteArray FATParser::readClustersChain(uint32_t startCluster)
{
	QByteArray result;

	if (!isFAT32 && startCluster == 0)
	{
		if (!disk.seek(root_offset))
		{
			emit errorOccurred(FatError::InvalidFile);
			return QByteArray();
		}
		return disk.read(bootSector.RootEntCnt * 32);
	}

	uint32_t cluster = startCluster;
	uint32_t endMarker = isFAT32 ? 0x0FFFFFF8 : 0xFFF8;

	while (cluster < endMarker)
	{
		QByteArray clusterData = readCluster(cluster);
		if (clusterData.isEmpty())
			break;

		result.append(clusterData);
		cluster = getNextCluster(cluster);

		if (cluster == 0 || cluster >= 0x0FFFFFF0)
			break;
	}

	return result;
}

FatEntry *FATParser::FatParseDirectory(uint32_t claster, FatEntry *parent)
{
	if (!isFAT32 && claster == 0)
	{
		if (!disk.seek(root_offset))
		{
			emit errorOccurred(FatError::InvalidFile);
			return createEmptyRoot();
		}
	}
	else
	{
		if (!disk.seek(clusterToOffset(root_offset)))
		{
			emit errorOccurred(FatError::InvalidFile);
			return createEmptyRoot();
		}
	}

	FatEntry *dir = new FatEntry;
	dir->name = "";
	dir->is_dir = true;
	dir->size = 0;
	dir->modified = QDateTime();
	dir->parent = parent;

	QByteArray dirData = readClustersChain(claster);
	QVector< QString > lfnParts;

	for (int i = 0; i + 32 <= dirData.size(); i += 32)
	{
		const uint8_t *entry = reinterpret_cast< const uint8_t * >(dirData.constData() + i);

		if (entry[0] == 0x00)
			break;

		uint8_t attr = entry[11];

		if (attr == 0x0F)
		{
			const lfnCatalog *lfn = reinterpret_cast< const lfnCatalog * >(entry);
			QString part;

			for (int j = 0; j < 5; ++j)
				if (lfn->name1[j] != 0xFFFF && lfn->name1[j] != 0)
					part += QChar(lfn->name1[j]);
			for (int j = 0; j < 6; ++j)
				if (lfn->name2[j] != 0xFFFF && lfn->name2[j] != 0)
					part += QChar(lfn->name2[j]);
			for (int j = 0; j < 2; ++j)
				if (lfn->name3[j] != 0xFFFF && lfn->name3[j] != 0)
					part += QChar(lfn->name3[j]);

			lfnParts.prepend(part.trimmed());
			continue;
		}

		const sfnCatalog *sfn = reinterpret_cast< const sfnCatalog * >(entry);
		QString name;

		if (!lfnParts.isEmpty())
		{
			name = QStringList::fromVector(lfnParts).join("");
			lfnParts.clear();
		}
		else
		{
			QString base = QString::fromLatin1(sfn->name, 8).trimmed().toLower();
			QString ext = QString::fromLatin1(sfn->name + 8, 3).trimmed().toLower();

			name = (ext.isEmpty()) ? base : base + "." + ext;
		}

		QDateTime dt;
		{
			int year = ((sfn->wrt_date >> 9) & 0x7F) + 1980;
			int month = (sfn->wrt_date >> 5) & 0x0F;
			int day = sfn->wrt_date & 0x1F;

			int hour = (sfn->wrt_time >> 11) & 0x1F;
			int min = (sfn->wrt_time >> 5) & 0x3F;

			dt = QDateTime(QDate(year, month, day), QTime(hour, min));
		}

		uint32_t fst_cluster = (static_cast< uint32_t >(sfn->fst_cluss_hi) << 16) | sfn->fst_class_lo;

		FatEntry *e = new FatEntry;
		e->name = name;
		e->is_dir = attr & 0x10;
		e->fst_cluster = e->is_dir ? 0 : fst_cluster;
		e->size = sfn->size;
		e->is_deleted = (entry[0] == 0xE5);
		e->modified = dt;
		e->parent = dir;

		if (name != "." && name != "..")
		{
			if (e->is_dir)
			{
				e->children = FatParseDirectory(fst_cluster, e)->children;
			}

			dir->children.append(e);
		}
	}

	return dir;
}

FatEntry *FATParser::createEmptyRoot()
{
	FatEntry *emptyRoot = new FatEntry;
	emptyRoot->name = "/";
	emptyRoot->is_dir = true;
	emptyRoot->size = 0;
	emptyRoot->children = QVector< FatEntry * >();
	emptyRoot->parent = nullptr;
	return emptyRoot;
}

FatEntry *FATParser::createDirectory(FatEntry *parentDir, const QString &name)
{
	if (name.isEmpty())
		return nullptr;

	FatEntry *newDir = new FatEntry();
	newDir->name = name;
	newDir->is_dir = true;
	newDir->parent = parentDir;
	newDir->modified = QDateTime::currentDateTime();

	parentDir->children.append(newDir);
	return newDir;
}
