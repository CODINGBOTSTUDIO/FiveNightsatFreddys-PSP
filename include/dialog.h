#ifndef DIALOG_H
#define DIALOG_H


#define OSL_DIALOG_CANCEL 1

#define OSL_DIALOG_OK 0

#define OSL_DIALOG_NONE 0

#define OSL_DIALOG_MESSAGE 1

#define OSL_DIALOG_ERROR 2

#define OSL_DIALOG_NETCONF 3

#define OSL_DIALOG_OSK 4

#define OSL_DIALOG_SAVELOAD 5

#define OSL_DIALOG_BROWSER 6

int oslDialogDrawAndWait(int dialogType);

int oslDialogIsActive();

#define OSL_DIALOG_STATUS_NONE PSP_UTILITY_DIALOG_NONE

#define OSL_DIALOG_STATUS_INIT PSP_UTILITY_DIALOG_INIT

#define OSL_DIALOG_STATUS_VISIBLE PSP_UTILITY_DIALOG_VISIBLE

#define OSL_DIALOG_STATUS_QUIT PSP_UTILITY_DIALOG_QUIT

#define OSL_DIALOG_STATUS_FINISHED PSP_UTILITY_DIALOG_FINISHED

int oslInitMessageDialog(const char *message, int enableYesno);

int oslInitErrorDialog(const unsigned int error);

void oslDrawDialog();

int oslGetDialogType();

int oslGetDialogStatus();

int oslGetDialogButtonPressed();

int oslInitNetDialog();

int oslDialogGetResult();

void oslEndDialog();


#endif
