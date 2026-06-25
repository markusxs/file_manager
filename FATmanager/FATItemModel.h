#pragma once
#include "FATParser.h"

#include <QStandardItemModel>

class FatItemModel : public QStandardItemModel
{
	Q_OBJECT

  public:
	explicit FatItemModel() {}

	void setEntry(FatEntry *entry);
	FatEntry *rootEntry();

  private:
	void buildTable(QStandardItem *parentItem, FatEntry *entry);
	FatEntry *f_rootEntry;
};
