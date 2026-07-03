#ifndef XAI_GOLDSRC_MENU_H
#define XAI_GOLDSRC_MENU_H

typedef struct edict_s edict_t;

int XaiGoldsrcMenu_Open(edict_t *player, const char *page,
                        int role_level, int human_admin, int english);
int XaiGoldsrcMenu_HandleSelection(edict_t *player, int selection,
                                   int role_level, int human_admin,
                                   int english, char *command,
                                   int command_size);
int XaiGoldsrcMenu_IsActive(edict_t *player);
void XaiGoldsrcMenu_Close(edict_t *player);
void XaiGoldsrcMenu_Disconnect(edict_t *player);
int XaiGoldsrcMenu_MaxItemsPerPage(void);
int XaiGoldsrcMenu_Debug(edict_t *player, char *buffer, int length);

#endif
