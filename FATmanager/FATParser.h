#pragma once

#include <QDateTime>
#include <QFile>
#include <QObject>
#include <QVector>

struct FatEntry
{
	QString name;
	bool is_dir;
	qint64 size;
	bool is_deleted;
	QDateTime modified;
	uint32_t fst_cluster;
	QVector< FatEntry * > children;
	FatEntry *parent;

	FatEntry() : is_dir(false), size(0), is_deleted(false), parent(nullptr) {}
	~FatEntry()
	{
		for (FatEntry *child : children)
		{
			delete child;
		}
	}
};

enum class FatError
{
	None,
	InvalidFile,
	InvalidBootSector,
	ReadError
};

class FATParser : public QObject
{
	Q_OBJECT

#pragma pack(push, 1)
	struct BootSector
	{
		uint8_t jmpBoot[3];
		char OEMName[8];
		uint16_t BytsPerSec;
		uint8_t SecPerClus;
		uint16_t RsvdSecCnt;
		uint8_t NumFATs;
		uint16_t RootEntCnt;
		uint16_t TotSec16;
		uint8_t Media;
		uint16_t FATSz16;
		uint16_t SecPerTrk;
		uint16_t NumHeads;
		uint32_t HiddSec;
		uint32_t TotSec32;

		uint32_t FATSz32;
		uint16_t ExtFlags;
		uint16_t FSVer;
		uint32_t RootClus;
		uint16_t FSInfo;
		uint16_t BkBootSec;
		uint8_t Reserved[12];
		uint8_t DrvNum;
		uint8_t Reserved1;
		uint8_t BootSig;
		uint32_t VolID;
		char VolLab[11];
		char FilSysType[8];
		uint8_t BootCode[420];
		uint16_t EndMarker;
	};

	struct sfnCatalog
	{
		char name[11];
		uint8_t attr;
		uint8_t ntres;
		uint8_t time_tenth;
		uint16_t time;
		uint16_t date;
		uint16_t lst_acc_date;
		uint16_t fst_cluss_hi;
		uint16_t wrt_time;
		uint16_t wrt_date;
		uint16_t fst_class_lo;
		uint32_t size;
	};

	struct lfnCatalog
	{
		uint8_t ord;
		char16_t name1[5];
		uint8_t attr;
		uint8_t type;
		uint8_t chksum;
		char16_t name2[6];
		uint16_t fst_clus_lo;
		char16_t name3[2];
	};
#pragma pack(pop)

	FatEntry *FatParseDirectory(uint32_t claster, FatEntry *parent);
	FatEntry *createEmptyRoot();
	QByteArray readCluster(uint32_t cluster);
	uint32_t getNextCluster(uint32_t cluster);
	BootSector bootSector;
	QFile disk;

	uint32_t clusterToOffset(uint32_t cluster)
	{
		return (data_offset + (cluster - 2) * bootSector.SecPerClus) * bootSector.BytsPerSec;
	}

	bool isFAT32;
	uint32_t FAT1_offset;
	uint32_t FAT2_offset;
	uint32_t root_offset;
	uint32_t data_offset;
	uint32_t root_cluster;

	bool is_path_set = false;

  public:
	explicit FATParser(const QString &path)
	{
		if (!path.isEmpty())
		{
			is_path_set = true;
			disk.setFileName(path);
		}
	}

	FatEntry *fat_prep();
	FatEntry *createDirectory(FatEntry *parentDir, const QString &name);
	QByteArray readClustersChain(uint32_t startCluster);
	bool isFat12()
	{
		uint32_t tot_sec = bootSector.TotSec16 ? bootSector.TotSec16 : bootSector.TotSec32;
		uint32_t data_sec = tot_sec - (bootSector.RsvdSecCnt + bootSector.FATSz16 * bootSector.NumFATs);
		uint32_t cluster_count = data_sec / bootSector.SecPerClus;

		return (cluster_count < 4085);
	}

	~FATParser()
	{
		if (disk.isOpen())
			disk.close();
	}

  signals:
	void errorOccurred(FatError code);
};
