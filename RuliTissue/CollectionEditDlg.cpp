#include "pch.h"
#include "RuliTissueDlgShared.h"   // CollectionEditDlg.h 포함

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CCollectionEditDlg, CDialogEx)
	ON_WM_CTLCOLOR()
	ON_BN_CLICKED(IDC_COL_COVER_PICK, &CCollectionEditDlg::OnPick)
	ON_BN_CLICKED(IDC_COL_COVER_CLEAR, &CCollectionEditDlg::OnClear)
END_MESSAGE_MAP()
