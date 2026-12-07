#include "pch.h"
#include "ScanProgressDlg.h"
#include <uxtheme.h>   // SetWindowTheme (진행 막대 색)

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
	CString Num(int n)   // 12345 → "12,345"
	{
		CString s;
		s.Format(L"%d", n);
		for (int i = s.GetLength() - 3; i > 0; i -= 3)
			s.Insert(i, L',');
		return s;
	}
}

CScanProgressDlg::CScanProgressDlg(LibScanProgress& prog, const std::atomic<bool>& done, Kind kind, CWnd* pParent)
	: CDialogEx(IDD_SCAN_PROGRESS, pParent), m_prog(prog), m_done(done), m_kind(kind)
{
}

BEGIN_MESSAGE_MAP(CScanProgressDlg, CDialogEx)
	ON_WM_TIMER()
	ON_WM_CTLCOLOR()
	ON_BN_CLICKED(IDC_SCAN_SKIP, &CScanProgressDlg::OnBnClickedSkip)
END_MESSAGE_MAP()

BOOL CScanProgressDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();
	m_theme.Apply(this);
	if (HICON icon = AfxGetApp()->LoadIcon(IDR_MAINFRAME))
	{
		SetIcon(icon, TRUE);
		SetIcon(icon, FALSE);
	}
	SetWindowText(m_kind == kStartup ? L"RuliTissue - 영상 파일 확인" : L"새로고침 - 등록 폴더 살펴보기");
	SetDlgItemText(IDC_SCAN_SKIP, m_kind == kStartup ? L"건너뛰기" : L"중단");
	if (CWnd* bar = GetDlgItem(IDC_SCAN_PROGRESS))
	{
		::SetWindowTheme(bar->GetSafeHwnd(), L"", L"");   // 테마를 끄면 막대 색을 정할 수 있음
		bar->SendMessage(PBM_SETBARCOLOR, 0, static_cast<LPARAM>(TCOL(TC_ACCENT)));
		bar->SendMessage(PBM_SETBKCOLOR, 0, static_cast<LPARAM>(TCOL(TC_EDIT)));
	}
	// 시작할 때는 메인 창이 아직 안 보임 → 화면 가운데
	CWnd* owner = GetOwner();
	if (!owner || !owner->IsWindowVisible())
		CenterWindow(CWnd::GetDesktopWindow());
	Update();
	SetTimer(1, 100, nullptr);
	return TRUE;
}

void CScanProgressDlg::SetText(UINT id, const CString& text)
{
	CString cur;
	GetDlgItemText(id, cur);
	if (cur != text)
		SetDlgItemText(id, text);
}

void CScanProgressDlg::SetMarquee(bool on)
{
	CWnd* bar = GetDlgItem(IDC_SCAN_PROGRESS);
	if (!bar || m_marquee == on)
		return;
	m_marquee = on;
	if (on)
	{
		bar->ModifyStyle(0, PBS_MARQUEE);
		bar->SendMessage(PBM_SETMARQUEE, TRUE, 30);
	}
	else
	{
		bar->SendMessage(PBM_SETMARQUEE, FALSE, 0);
		bar->ModifyStyle(PBS_MARQUEE, 0);
		m_barMax = -1;
	}
}

void CScanProgressDlg::SetBar(int pos, int total)
{
	SetMarquee(false);
	CWnd* bar = GetDlgItem(IDC_SCAN_PROGRESS);
	if (!bar)
		return;
	const int mx = (std::max)(1, total);
	if (mx != m_barMax)
	{
		bar->SendMessage(PBM_SETRANGE32, 0, mx);
		m_barMax = mx;
	}
	bar->SendMessage(PBM_SETPOS, (std::min)((std::max)(0, pos), mx), 0);
}

void CScanProgressDlg::Update()
{
	if (m_done)
	{
		KillTimer(1);
		EndDialog(m_prog.cancel ? IDCANCEL : IDOK);
		return;
	}
	const bool startup = (m_kind == kStartup);
	const int stage = m_prog.stage;
	const int done = m_prog.done, total = m_prog.total, found = m_prog.found;
	ULONGLONG since = 0;
	const CString cur = m_prog.Current(&since);

	CString info, step, count;
	switch (stage)
	{
	case LibScanProgress::kFolders:
		info = startup ? L"등록된 영상이 제자리에 있는지 확인하고 있습니다.\n먼저 등록 폴더에 연결할 수 있는지 봅니다."
		               : L"등록 폴더에 연결할 수 있는지 확인하고 있습니다.";
		step.Format(L"폴더 확인 중 (%d / %d): %s", (std::min)(done + 1, total), total, static_cast<LPCWSTR>(cur));
		SetBar(done, total);
		break;
	case LibScanProgress::kFiles:
		info = L"등록된 영상이 제자리에 있는지 확인하고 있습니다.\n(옮기거나 이름을 바꾼 영상이 있으면 기존 정보에 다시 연결합니다)";
		step = L"파일 확인 중: " + cur;
		count = Num(done) + L" / " + Num(total);
		SetBar(done, total);
		break;
	default:   // kScan · kRelink
		info = startup ? L"원래 자리에 없는 영상이 있습니다 (옮기거나 이름을 바꾼 경우).\n정보가 사라지지 않게 등록 폴더에서 같은 영상을 찾아\n기존 정보에 다시 연결합니다."
		               : L"등록 폴더를 다시 살펴보고 있습니다.\n새 영상은 임시 목록에 추가하고, 옮기거나 이름을 바꾼 영상은\n기존 정보에 다시 연결합니다.";
		if (stage == LibScanProgress::kScan)
			step.Format(L"폴더 살펴보는 중 (%d / %d): %s", (std::min)(done + 1, total), total, static_cast<LPCWSTR>(cur));
		else
			step = L"찾은 영상을 기존 정보에 맞추는 중...";
		count = L"찾은 영상 " + Num(found) + L"개";
		SetMarquee(true);   // 폴더 안 파일 수는 미리 모름
		break;
	}

	CString wait;
	if (m_prog.cancel)
		wait = L"멈추는 중... (지금 확인 중인 드라이브가 응답하면 멈춥니다)";
	else if (since != 0 && ::GetTickCount64() - since > 1500)
		wait = L"응답 기다리는 중 - 절전 중인 디스크가 깨어나거나\n네트워크 드라이브에 연결하는 중일 수 있습니다.";

	SetText(IDC_SCAN_INFO, info);
	SetText(IDC_SCAN_STEP, step);
	SetText(IDC_SCAN_COUNT, count);
	SetText(IDC_SCAN_WAIT, wait);
}

void CScanProgressDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == 1)
	{
		Update();
		return;
	}
	CDialogEx::OnTimer(nIDEvent);
}

void CScanProgressDlg::OnBnClickedSkip()
{
	// 스레드가 멈추면(done) Update 가 닫음
	m_prog.cancel = true;
	if (CWnd* b = GetDlgItem(IDC_SCAN_SKIP))
		b->EnableWindow(FALSE);
	Update();
}

void CScanProgressDlg::OnCancel()
{
	OnBnClickedSkip();   // 닫기(X) · Esc 도 같음 - 바로 닫지 않고 스레드가 멈추길 기다림
}

HBRUSH CScanProgressDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	if (HBRUSH br = m_theme.CtlColor(pDC, pWnd, nCtlColor))
		return br;
	return CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);
}
