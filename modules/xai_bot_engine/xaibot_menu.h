#ifndef XAIBOT_MENU_H
#define XAIBOT_MENU_H

#ifdef __cplusplus
extern "C" {
#endif

void XaibotMenu_RegisterCommands(void);
void XaibotMenu_Show(void);
void XaibotMenu_HandleSet(const char *key, const char *value);
void XaibotMenu_PrintStatus(void);
void XaibotMenu_Execute(const char *cmd, const char *arg1, const char *arg2);
void XaibotMenu_SetOutputClient(edict_t *client);
void XaibotMenu_SetOutputPrivilege(int privileged);

#ifdef __cplusplus
}
#endif

#endif
