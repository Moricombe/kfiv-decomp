#ifndef KF4_QUICK_SLOTS_H
#define KF4_QUICK_SLOTS_H
/* UI-facing IDs: absolute item/weapon IDs, magic FAMILY (1..30). */
#define KF4_Q_WEAPONS 0
#define KF4_Q_MAGIC 1
#define KF4_Q_ITEMS 2
int KF4QuickUI_Count(int tab);
int KF4QuickUI_Limit(int tab);
int KF4QuickUI_Id(int tab, int slot);
int KF4QuickUI_Active(int tab);
int KF4QuickUI_Available(int tab, int id);
int KF4QuickUI_NameId(int tab, int id);
int KF4QuickUI_Assign(int tab, int slot, int id);
int KF4QuickUI_Remove(int tab, int slot);
int KF4QuickUI_Move(int tab, int from, int to);
/* Serialized v3 ring payload, not a C struct (stable byte layout). */
#define KF4_QUICK_SAVE_SIZE 20
int KF4QuickSave_Valid(const unsigned char *p);
void KF4QuickSave_Write(unsigned char *p);
void KF4QuickSave_Read(const unsigned char *p); /* NULL clears all rings */
#endif
