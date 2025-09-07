#ifndef PUBLIC_INTERFACE_H
#define  PUBLIC_INTERFACE_H

enum{
	
	TxMsuList,
	Ss7PcmList,
	ClientList,
	DpcList,
	LogList,
	RcvMsuList,
	Mtp2StatusList
};

void InitSs7PcmList(void);
void DeleteAllItems(int type);
void InsertItem(int typelist,int Item,const char *str);
void SetItemText(int typelist,int nItem, int nSubItem, const char * str);
void InitDpcLIst(void);
void InitClientList(void);
void EnDisplayL32Msu(bool bChecked);
void EnDisplayL23Msu(bool bChecked);
void DisplayWritetoLog(bool bChecked);
void ReadDefaultValue();

#endif
