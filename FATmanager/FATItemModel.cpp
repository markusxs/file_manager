#include "FATItemModel.h"

#include <QDebug>

void FatItemModel::setEntry(FatEntry *entry)
{
	f_rootEntry = entry;
	clear();

	setHorizontalHeaderLabels({ "Name", "Size", "Time" });

	if (entry && entry->parent)
	{
		QStandardItem *parentItem = new QStandardItem("..");
		parentItem->setData(QVariant::fromValue(nullptr));
		appendRow(parentItem);
	}

	if (entry && !entry->children.isEmpty())
	{
		for (FatEntry *child : entry->children)
		{
			buildTable(invisibleRootItem(), child);
		}
	}
	else
	{
		QStandardItem *emptyItem = new QStandardItem("No data");
		emptyItem->setEnabled(false);
		appendRow(emptyItem);
	}
}

void FatItemModel::buildTable(QStandardItem *parentItem, FatEntry *entry)
{
	QString label = entry->name.trimmed();
	if (entry->is_deleted)
		label = "[deleted] " + label;

	QStandardItem *nameItem = new QStandardItem(label);
	nameItem->setData(QVariant::fromValue(static_cast< void * >(entry)));

	QString sizeText = entry->is_dir ? "<Dir>" : (QLocale().toString(entry->size) + " B");
	QStandardItem *sizeItem = new QStandardItem(sizeText);
    sizeItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

	QStandardItem *dateItem = new QStandardItem(entry->modified.toString("dd.MM.yyyy hh:mm"));

	QList< QStandardItem * > rowItems;
	rowItems << nameItem << sizeItem << dateItem;

	parentItem->appendRow(rowItems);
}

FatEntry *FatItemModel::rootEntry()
{
	return f_rootEntry;
}
