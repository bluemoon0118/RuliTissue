#include "pch.h"
#include "RuliTissueDlgShared.h"   // FolderManageDlg.h 포함

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CFolderChipList, CWnd)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_MOUSEMOVE()
	ON_MESSAGE(WM_MOUSELEAVE, &CFolderChipList::OnMouseLeave)
	ON_WM_MOUSEWHEEL()
END_MESSAGE_MAP()

BEGIN_MESSAGE_MAP(CFolderManageDlg, CDialogEx)
	ON_WM_CTLCOLOR()
	ON_WM_DEVICECHANGE()
	ON_WM_TIMER()
	ON_WM_DESTROY()
	ON_BN_CLICKED(IDC_FM_ADD, &CFolderManageDlg::OnAdd)
END_MESSAGE_MAP()
