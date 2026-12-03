#ifndef SAVELOAD_H
#define SAVELOAD_H


#define OSL_SAVELOAD_CANCEL 1

#define OSL_SAVELOAD_OK 0

#define OSL_DIALOG_SAVE 1

#define OSL_DIALOG_LOAD 2

#define OSL_DIALOG_DELETE 3

struct oslSaveLoad {
	char gameTitle[0x80];
	char gameID[13];
	char saveName[20];
	char savedataTitle[0x80];
	char detail[0x400];
	char (*nameList)[20];
	unsigned char *pic1;
	unsigned int size_pic1;
	unsigned char *icon0;
	unsigned int size_icon0;
	int dialogType;
	void *data;
	int dataSize;
};

void oslInitSaveDialog(struct oslSaveLoad *saveData);

void oslInitMultiSaveDialog(struct oslSaveLoad *saveData);

void oslInitSingleSaveDialog(struct oslSaveLoad *saveData);

void oslInitAutoSaveDialog(struct oslSaveLoad *saveData);

void oslInitLoadDialog(struct oslSaveLoad *loadData);

void oslInitMultiLoadDialog(struct oslSaveLoad *loadData);

void oslInitSingleLoadDialog(struct oslSaveLoad *loadData);

void oslInitAutoLoadDialog(struct oslSaveLoad *loadData);

void oslInitDeleteDialog(struct oslSaveLoad *deleteData);

void oslDrawSaveLoad(void);

int oslGetLoadSaveStatus(void);

int oslGetSaveLoadType(void);

int oslSaveLoadGetResult(void);

void oslEndSaveLoadDialog(void);


#endif
