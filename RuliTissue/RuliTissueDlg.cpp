#include "pch.h"
#include "RuliTissueDlgShared.h"   // 포함 파일 · 도우미 (나눠진 RuliTissueDlg_*.cpp 와 함께 씀)

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// ---------------------------------------------------------------------------

CRuliTissueDlg::CRuliTissueDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_RULITISSUE_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CRuliTissueDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST_VIDEOS, m_list);
	DDX_Control(pDX, IDC_EDIT_SEARCH, m_editSearch);
	DDX_Control(pDX, IDC_COMBO_FILTER, m_comboFilter);
	DDX_Control(pDX, IDC_COMBO_SORT, m_comboSort);
	DDX_Control(pDX, IDC_COMBO_PAGESIZE, m_comboPageSize);
	DDX_Control(pDX, IDC_COMBO_TREEMAP_BASIS, m_comboTmBasis);
	DDX_Control(pDX, IDC_EDIT_ACTORS, m_editActors);
	DDX_Control(pDX, IDC_EDIT_VALIASES, m_editVAliases);
	DDX_Control(pDX, IDC_EDIT_STUDIO, m_editStudio);
	DDX_Control(pDX, IDC_DATE_RELEASE, m_dateRelease);
	DDX_Control(pDX, IDC_COMBO_CENSOR, m_comboCensor);
	DDX_Control(pDX, IDC_LIST_CATEGORY, m_listCat);
	DDX_Control(pDX, IDC_EDIT_TAGS, m_editTags);
	DDX_Control(pDX, IDC_EDIT_MEMO, m_editMemo);
	DDX_Control(pDX, IDC_EDIT_CODE, m_editCode);
	DDX_Control(pDX, IDC_EDIT_SERIES, m_editSeries);
	DDX_Control(pDX, IDC_EDIT_TITLE, m_editTitle);
	DDX_Control(pDX, IDC_STATIC_NAME, m_staticName);
	DDX_Control(pDX, IDC_STATIC_STATUS, m_staticStatus);
	DDX_Control(pDX, IDC_STATIC_IMAGE, m_staticImage);
	DDX_Control(pDX, IDC_PREVIEW, m_preview);
}

BEGIN_MESSAGE_MAP(CRuliTissueDlg, CDialogEx)
	ON_WM_SIZE()
	ON_WM_DEVICECHANGE()
	ON_WM_DROPFILES()
	ON_WM_MOVE()
	ON_WM_GETMINMAXINFO()
	ON_WM_CLOSE()
	ON_WM_CTLCOLOR()
	ON_WM_DRAWITEM()
	ON_WM_CONTEXTMENU()
	ON_WM_TIMER()
	ON_WM_DESTROY()

	ON_BN_CLICKED(IDC_BTN_ADDFOLDER, &CRuliTissueDlg::OnBnClickedAddFolder)
	ON_BN_CLICKED(IDC_BTN_REMOVEFOLDER, &CRuliTissueDlg::OnBnClickedRemoveFolder)
	ON_BN_CLICKED(IDC_BTN_REFRESH, &CRuliTissueDlg::OnBnClickedRefresh)
	ON_BN_CLICKED(IDC_BTN_RESCAN, &CRuliTissueDlg::OnBnClickedRescan)
	ON_BN_CLICKED(IDC_BTN_EXPORTTXT, &CRuliTissueDlg::OnBnClickedExportTxt)
	ON_BN_CLICKED(IDC_BTN_ACTORS, &CRuliTissueDlg::OnBnClickedActors)
	ON_BN_CLICKED(IDC_BTN_TOOLS, &CRuliTissueDlg::OnBnClickedTools)
	ON_BN_CLICKED(IDC_BTN_SETTINGS, &CRuliTissueDlg::OnBnClickedSettings)
	ON_BN_CLICKED(IDC_BTN_CHANGEIMAGE, &CRuliTissueDlg::OnBnClickedChangeImage)
	ON_BN_CLICKED(IDC_BTN_SEARCHIMAGE, &CRuliTissueDlg::OnBnClickedSearchImage)
	ON_BN_CLICKED(IDC_BTN_PICKACTORS, &CRuliTissueDlg::OnBnClickedPickActors)
	ON_STN_CLICKED(IDC_STATIC_RATING_LBL, &CRuliTissueDlg::OnStnClickedRatingLabel)
	ON_BN_CLICKED(IDC_BTN_PICKSTUDIO, &CRuliTissueDlg::OnBnClickedPickStudio)
	ON_BN_CLICKED(IDC_BTN_PICKTAGS, &CRuliTissueDlg::OnBnClickedPickTags)
	ON_BN_CLICKED(IDC_BTN_PICKVALIASES, &CRuliTissueDlg::OnBnClickedPickVAliases)
	ON_COMMAND(ID_MANAGE_ACTORS, &CRuliTissueDlg::OnManageActors)
	ON_COMMAND(ID_MANAGE_STUDIOS, &CRuliTissueDlg::OnManageStudios)
	ON_COMMAND(ID_MANAGE_TAGS, &CRuliTissueDlg::OnManageTags)
	ON_COMMAND(ID_MANAGE_SERIES, &CRuliTissueDlg::OnManageSeries)
	ON_COMMAND(ID_MANAGE_FILES, &CRuliTissueDlg::OnManageFiles)
	ON_COMMAND(ID_MANAGE_CHECK, &CRuliTissueDlg::OnManageCheck)
	ON_COMMAND(ID_MANAGE_DUPS, &CRuliTissueDlg::OnManageDups)
	ON_COMMAND(ID_MANAGE_STORAGE, &CRuliTissueDlg::OnManageStorage)
	ON_COMMAND(ID_MANAGE_PLUGINS, &CRuliTissueDlg::OnManagePlugins)
	ON_COMMAND_RANGE(ID_PLUGIN_FIRST, ID_PLUGIN_LAST, &CRuliTissueDlg::OnPluginCommand)
	ON_COMMAND(ID_VIDEO_CHECK, &CRuliTissueDlg::OnVideoCheck)
	ON_COMMAND(ID_VIDEO_CHECKCHECKED, &CRuliTissueDlg::OnVideoCheckChecked)
	ON_BN_CLICKED(IDC_BTN_ACTOR_BACK, &CRuliTissueDlg::OnBnClickedActorBack)
	ON_BN_CLICKED(IDC_DRILL_VIEW_GRID, &CRuliTissueDlg::OnBnClickedDrillViewGrid)
	ON_BN_CLICKED(IDC_DRILL_VIEW_YEAR, &CRuliTissueDlg::OnBnClickedDrillViewYear)
	ON_BN_CLICKED(IDC_STUDIO_VIEW_GRID, &CRuliTissueDlg::OnBnClickedStudioViewGrid)
	ON_BN_CLICKED(IDC_STUDIO_VIEW_LIST, &CRuliTissueDlg::OnBnClickedStudioViewList)
	ON_BN_CLICKED(IDC_STUDIO_VIEW_TREE, &CRuliTissueDlg::OnBnClickedStudioViewTree)
	ON_BN_CLICKED(IDC_VIDEO_VIEW_H, &CRuliTissueDlg::OnBnClickedVideoViewH)
	ON_BN_CLICKED(IDC_VIDEO_VIEW_V, &CRuliTissueDlg::OnBnClickedVideoViewV)
	ON_BN_CLICKED(IDC_VIDEO_MODE_GRID, &CRuliTissueDlg::OnBnClickedVideoModeGrid)
	ON_BN_CLICKED(IDC_VIDEO_MODE_LIST, &CRuliTissueDlg::OnBnClickedVideoModeList)
	ON_BN_CLICKED(IDC_VIDEO_MODE_PACKAGE, &CRuliTissueDlg::OnBnClickedVideoModePackage)

	ON_BN_CLICKED(IDC_VIDEO_MODE_WALL, &CRuliTissueDlg::OnBnClickedVideoModeWall)
	ON_BN_CLICKED(IDC_VIDEO_MODE_LABEL, &CRuliTissueDlg::OnBnClickedVideoModeLabel)
	ON_NOTIFY(NM_CLICK, IDC_LIST_VIDEOS, &CRuliTissueDlg::OnNmClickList)
	ON_NOTIFY(NM_CUSTOMDRAW, IDC_LIST_VIDEOS, &CRuliTissueDlg::OnNmCustomDrawList)
	ON_NOTIFY(NM_CUSTOMDRAW, IDC_LIST_CATEGORY, &CRuliTissueDlg::OnNmCustomDrawCat)
	ON_COMMAND_RANGE(IDC_ACTOR_GENDER_ALL, IDC_ACTOR_GENDER_M, &CRuliTissueDlg::OnGenderButton)
	ON_COMMAND_RANGE(IDC_ACTOR_VIEW_GRID, IDC_ACTOR_VIEW_TREEMAP, &CRuliTissueDlg::OnActorViewButton)
	ON_CBN_SELCHANGE(IDC_COMBO_TREEMAP_BASIS, &CRuliTissueDlg::OnCbnSelchangeTreemapBasis)
	ON_BN_CLICKED(IDC_GENRE_HIDE, &CRuliTissueDlg::OnBnClickedGenreHide)
	ON_BN_CLICKED(IDC_BTN_COPYCODE, &CRuliTissueDlg::OnBnClickedCopyCode)

	ON_BN_CLICKED(IDC_DETAIL_BAR, &CRuliTissueDlg::OnBnClickedDetailBar)
	ON_BN_CLICKED(IDC_GENRE_ALL, &CRuliTissueDlg::OnBnClickedGenreAll)
	ON_COMMAND(ID_ACTOR_SHOWVIDEOS, &CRuliTissueDlg::OnActorShowVideos)
	ON_COMMAND(ID_ACTOR_EDIT, &CRuliTissueDlg::OnActorEdit)
	ON_COMMAND(ID_CAT_DELETE, &CRuliTissueDlg::OnCatDelete)
	ON_COMMAND(ID_CAT_MERGE, &CRuliTissueDlg::OnCatMerge)
	ON_COMMAND(ID_STUDIO_MERGE, &CRuliTissueDlg::OnStudioMerge)
	ON_COMMAND(ID_STUDIO_MERGECHECKED, &CRuliTissueDlg::OnStudioMergeChecked)
	ON_COMMAND(ID_ACTOR_DELETE, &CRuliTissueDlg::OnActorDelete)
	ON_COMMAND(ID_ACTOR_MERGE, &CRuliTissueDlg::OnActorMerge)
	ON_COMMAND(ID_ACTOR_DELETECHECKED, &CRuliTissueDlg::OnActorDeleteChecked)
	ON_COMMAND(ID_ACTOR_UNCHECKALL, &CRuliTissueDlg::OnActorUncheckAll)
	ON_COMMAND(ID_ACTOR_CHECKNOVIDEO, &CRuliTissueDlg::OnActorCheckNoVideo)
	ON_COMMAND(ID_CAT_DELETECHECKED, &CRuliTissueDlg::OnCatDeleteChecked)
	ON_COMMAND(ID_CAT_UNCHECKALL, &CRuliTissueDlg::OnCatUncheckAll)
	ON_COMMAND(ID_VIDEO_DELETECHECKED, &CRuliTissueDlg::OnVideoDeleteChecked)
	ON_COMMAND(ID_VIDEO_UNCHECKALL, &CRuliTissueDlg::OnVideoUncheckAll)
	ON_COMMAND(ID_CHECK_ALL, &CRuliTissueDlg::OnCheckAll)
	ON_COMMAND(ID_ACTOR_MERGECHECKED, &CRuliTissueDlg::OnActorMergeChecked)
	ON_COMMAND(ID_VIDEO_TEXTINFO, &CRuliTissueDlg::OnVideoTextInfo)
	ON_COMMAND(ID_VIDEO_PASTEINFO, &CRuliTissueDlg::OnVideoPasteInfo)
	ON_COMMAND(ID_VIDEO_SCREENSHOT, &CRuliTissueDlg::OnVideoScreenshot)
	ON_COMMAND(ID_VIDEO_COVERPICK, &CRuliTissueDlg::OnVideoCoverPick)
	ON_COMMAND(ID_VIDEO_PLAY_EXTERNAL, &CRuliTissueDlg::OnVideoPlayExternal)
	ON_COMMAND(ID_VIDEO_CLEARPLAY, &CRuliTissueDlg::OnVideoClearPlay)
	ON_COMMAND(ID_VIDEO_CLEARPLAYCHECKED, &CRuliTissueDlg::OnVideoClearPlayChecked)
	ON_COMMAND(ID_VIDEO_REFRESHITEM, &CRuliTissueDlg::OnVideoRefreshItem)
	ON_MESSAGE(WM_APP_SHOT_PROGRESS, &CRuliTissueDlg::OnShotProgress)
	ON_MESSAGE(WM_APP_SHOT_DONE, &CRuliTissueDlg::OnShotDone)
	ON_COMMAND(ID_VIDEO_MAKEPREVIEW, &CRuliTissueDlg::OnVideoMakePreview)
	ON_COMMAND(ID_VIDEO_MAKEPREVIEWCHECKED, &CRuliTissueDlg::OnVideoMakePreviewChecked)
	ON_MESSAGE(WM_APP_PREVIEW_DONE, &CRuliTissueDlg::OnPreviewDone)
	ON_COMMAND(ID_NEW_ACTOR, &CRuliTissueDlg::OnNewActor)
	ON_COMMAND(ID_NEW_STUDIO, &CRuliTissueDlg::OnNewStudio)
	ON_COMMAND(ID_NEW_LABEL, &CRuliTissueDlg::OnNewLabel)
	ON_COMMAND(ID_NEW_TAG, &CRuliTissueDlg::OnNewTag)
	ON_COMMAND(ID_ACTOR_TEXTINFO, &CRuliTissueDlg::OnActorTextInfo)
	ON_COMMAND(ID_ACTOR_PASTEINFO, &CRuliTissueDlg::OnActorPasteInfo)
	ON_BN_CLICKED(IDC_BTN_SAVE, &CRuliTissueDlg::OnBnClickedSave)
	ON_BN_CLICKED(IDC_BTN_RENAME, &CRuliTissueDlg::OnBnClickedRename)
	ON_BN_CLICKED(IDC_BTN_DELETE, &CRuliTissueDlg::OnBnClickedDelete)
	ON_BN_CLICKED(IDC_BTN_EXPLORER, &CRuliTissueDlg::OnBnClickedExplorer)
	ON_BN_CLICKED(IDC_BTN_OPENDB, &CRuliTissueDlg::OnBnClickedOpenDb)
	ON_BN_CLICKED(IDC_BTN_APPLYDB, &CRuliTissueDlg::OnBnClickedApplyDb)
	ON_BN_CLICKED(IDC_BTN_OPENDEFAULT, &CRuliTissueDlg::OnBnClickedOpenDefault)

	ON_EN_CHANGE(IDC_EDIT_SEARCH, &CRuliTissueDlg::OnEnChangeSearch)
	ON_CBN_SELCHANGE(IDC_COMBO_FILTER, &CRuliTissueDlg::OnCbnSelchangeFilter)
	ON_CBN_SELCHANGE(IDC_COMBO_SORT, &CRuliTissueDlg::OnCbnSelchangeSort)
	ON_BN_CLICKED(IDC_BTN_SORTDIR, &CRuliTissueDlg::OnBnClickedSortDir)
	ON_EN_CHANGE(IDC_EDIT_ACTORS, &CRuliTissueDlg::OnEnChangeActors)
	ON_EN_CHANGE(IDC_EDIT_VALIASES, &CRuliTissueDlg::OnEnChangeVAliases)
	ON_EN_CHANGE(IDC_EDIT_STUDIO, &CRuliTissueDlg::OnEnChangeStudio)
	ON_EN_CHANGE(IDC_EDIT_TAGS, &CRuliTissueDlg::OnEnChangeTags)
	ON_EN_CHANGE(IDC_EDIT_MEMO, &CRuliTissueDlg::OnDetailsChanged)
	ON_EN_CHANGE(IDC_NAMED_MEMO, &CRuliTissueDlg::OnNamedMemoChanged)
	ON_EN_KILLFOCUS(IDC_NAMED_MEMO, &CRuliTissueDlg::OnNamedMemoKillFocus)
	ON_EN_CHANGE(IDC_EDIT_CODE, &CRuliTissueDlg::OnDetailsChanged)
	ON_EN_CHANGE(IDC_EDIT_SERIES, &CRuliTissueDlg::OnDetailsChanged)
	ON_EN_CHANGE(IDC_EDIT_TITLE, &CRuliTissueDlg::OnDetailsChanged)
	ON_NOTIFY(DTN_DATETIMECHANGE, IDC_DATE_RELEASE, &CRuliTissueDlg::OnDtnReleaseChanged)
	ON_CBN_SELCHANGE(IDC_COMBO_CENSOR, &CRuliTissueDlg::OnCbnSelchangeCensor)

	ON_NOTIFY(LVN_GETDISPINFO, IDC_LIST_VIDEOS, &CRuliTissueDlg::OnLvnGetDispInfo)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_VIDEOS, &CRuliTissueDlg::OnLvnItemChanged)
	ON_NOTIFY(LVN_COLUMNCLICK, IDC_LIST_VIDEOS, &CRuliTissueDlg::OnLvnColumnClick)
	ON_NOTIFY(LVN_KEYDOWN, IDC_LIST_VIDEOS, &CRuliTissueDlg::OnLvnKeyDown)
	ON_NOTIFY(LVN_BEGINLABELEDIT, IDC_LIST_VIDEOS, &CRuliTissueDlg::OnLvnBeginLabelEdit)
	ON_NOTIFY(LVN_ENDLABELEDIT, IDC_LIST_VIDEOS, &CRuliTissueDlg::OnLvnEndLabelEdit)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_VIDEOS, &CRuliTissueDlg::OnNmDblclkList)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_CATEGORY, &CRuliTissueDlg::OnNmDblclkCategory)
	ON_NOTIFY(LVN_KEYDOWN, IDC_LIST_CATEGORY, &CRuliTissueDlg::OnLvnCatKeyDown)

	ON_CONTROL_RANGE(BN_CLICKED, IDC_RADIO_VIDEO, IDC_RADIO_COLLECTION, &CRuliTissueDlg::OnModeChanged)
	ON_BN_CLICKED(IDC_BTN_HOME, &CRuliTissueDlg::OnBnClickedHome)
	ON_COMMAND(ID_COL_NEW, &CRuliTissueDlg::OnNewCollection)
	ON_COMMAND(ID_COL_ADD_NEW, &CRuliTissueDlg::OnCollectionAddNew)
	ON_COMMAND(ID_COL_REMOVE, &CRuliTissueDlg::OnCollectionRemove)
	ON_COMMAND_RANGE(ID_COL_ADD_FIRST, ID_COL_ADD_LAST, &CRuliTissueDlg::OnCollectionAdd)
	ON_CONTROL_RANGE(BN_CLICKED, IDC_PAGE_FIRST, IDC_PAGE_LAST, &CRuliTissueDlg::OnPageButton)
	ON_CBN_SELCHANGE(IDC_COMBO_PAGESIZE, &CRuliTissueDlg::OnCbnSelchangePageSize)
	ON_CONTROL_RANGE(BN_CLICKED, IDC_RADIO_LISTVIEW, IDC_RADIO_GRIDVIEW, &CRuliTissueDlg::OnViewStyleChanged)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_CATEGORY, &CRuliTissueDlg::OnLvnCatItemChanged)
	ON_NOTIFY(LVN_COLUMNCLICK, IDC_LIST_CATEGORY, &CRuliTissueDlg::OnLvnCatColumnClick)
	ON_MESSAGE(WM_APP_REBUILD_CATS, &CRuliTissueDlg::OnRebuildCategories)
	ON_MESSAGE(WM_APP_CARD_MEDIA, &CRuliTissueDlg::OnCardMediaReady)
	ON_MESSAGE(WM_APP_COVER_READY, &CRuliTissueDlg::OnCoverReady)
END_MESSAGE_MAP()

// ---------------------------------------------------------------------------
// 초기화

BOOL CRuliTissueDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 창 제목: 프로그램 이름 + 버전 (Version.h 에서 관리, 리소스 CAPTION 에는 버전을 적지 않음)
	SetWindowText(_T(APP_NAME_STR) _T(" v") _T(APP_VERSION_STR));
	// SFW: 배우 · 영상 이미지 모자이크 (설정 창) - 이미지를 읽기 전에
	SetSfwMosaic(AfxGetApp()->GetProfileInt(L"Settings", L"Sfw", 0) != 0);

	SetIcon(m_hIcon, TRUE);
	SetIcon(m_hIcon, FALSE);

	// 목록 컨트롤 (가상 목록: LVS_OWNERDATA)
	// 목록 컨트롤 (가상 목록) = 선택 관리 + 영상 탭 [리스트] 보기 (스프레드시트, 첫 열 체크 칸)
	m_list.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_CHECKBOXES |
		LVS_EX_DOUBLEBUFFER | LVS_EX_HEADERDRAGDROP | LVS_EX_LABELTIP);
	m_list.SetCallbackMask(LVIS_STATEIMAGEMASK);   // 체크 칸 상태는 LVN_GETDISPINFO 로 (m_videoChecked)
	{
		// [리스트] 글꼴: 기본 글꼴보다 1pt 크게 (목록에 주면 열 머리글도 같은 글꼴)
		LOGFONT lf = {};
		GetFont()->GetLogFont(&lf);
		CClientDC sdc(this);
		const int dpi = (std::max)(1, sdc.GetDeviceCaps(LOGPIXELSY));
		const double pt = std::abs(lf.lfHeight) * 72.0 / dpi;
		lf.lfHeight = -static_cast<LONG>(std::lround((pt + 1.0) * dpi / 72.0));
		if (m_listFont.CreateFontIndirect(&lf))
			m_list.SetFont(&m_listFont);
		// 품번: 목록 글꼴보다 1pt 더 크게 + 굵게
		lf.lfHeight = -static_cast<LONG>(std::lround((pt + 2.0) * dpi / 72.0));
		lf.lfWeight = FW_BOLD;
		m_listCodeFont.CreateFontIndirect(&lf);
		// [레이블] 보기 칸 글꼴: [리스트] 글꼴보다 1pt 씩 크게 (글자 · 배우 칩 / 품번 굵게)
		lf.lfHeight = -static_cast<LONG>(std::lround((pt + 3.0) * dpi / 72.0));
		m_lblCodeFont.CreateFontIndirect(&lf);
		lf.lfWeight = FW_NORMAL;
		lf.lfHeight = -static_cast<LONG>(std::lround((pt + 2.0) * dpi / 72.0));
		m_lblFont.CreateFontIndirect(&lf);
	}
	{
		// 첫 열: 체크 칸 + 커버 이미지 (줄 높이는 빈 작은 아이콘 목록의 높이로 - 커버 3:2)
		m_listCoverH = (std::max)(64, DY(60));   // 예전 DY(30) 의 2배
		m_listCoverW = m_listCoverH * 3 / 2;
		m_listRowImages.Create(1, m_listCoverH, ILC_COLOR32, 1, 1);
		m_list.SetImageList(&m_listRowImages, LVSIL_SMALL);
		const int stateW = ::GetSystemMetrics(SM_CXSMICON) + 6;   // 체크 칸 자리
		m_list.InsertColumn(LC_COVER, L"", LVCFMT_LEFT, stateW + m_listCoverW + 8);
	}
	m_list.InsertColumn(LC_CODE,     L"품번",          LVCFMT_LEFT,  DX(62));
	m_list.InsertColumn(LC_RELEASE,  L"날짜",          LVCFMT_LEFT,  DX(48));
	m_listStarBandH = DY(13);   // 상세 별점 컨트롤 높이 (rowH)
	m_list.InsertColumn(LC_RATING,   L"별점",          LVCFMT_LEFT,  CStarRatingCtrl::StarsWidth(m_listStarBandH, 5) + DX(18) + 8);   // 별 5개 + 점수 글자
	m_list.InsertColumn(LC_DURATION, L"길이",          LVCFMT_RIGHT, DX(36));
	m_list.InsertColumn(LC_PLAY,     L"재생",          LVCFMT_RIGHT, DX(32));   // 재생 횟수 (0 이면 빈칸)
	m_list.InsertColumn(LC_STUDIO,   L"제작사 / 레이블", LVCFMT_LEFT, DX(100));
	m_list.InsertColumn(LC_ACTORS,   L"배우",          LVCFMT_LEFT,  DX(110));
	m_list.InsertColumn(LC_TAGS,     L"태그",          LVCFMT_LEFT,  DX(140));
	if (CHeaderCtrl* hdr = m_list.GetHeaderCtrl())
	{
		m_listHeader.SubclassWindow(hdr->GetSafeHwnd());   // 어두운 열 머리글 (정렬 삼각형 포함)
		m_listHeader.SetBold(true);                        // 첫 줄(열 제목)은 굵게
	}
	CDarkDialogTheme::ThemeChild(m_list.GetSafeHwnd());     // 어두운 선택 표시 · 체크 칸

	// 별점 필터
	m_comboFilter.AddString(L"전체");
	for (int i = 1; i <= 5; ++i)
	{
		CString s;
		s.Format(L"%s 이상", static_cast<LPCWSTR>(RatingText(i * 2)));
		m_comboFilter.AddString(s);
	}
	m_comboFilter.SetCurSel(0);

	// 페이지당 개수 (각 탭 목록 위 도구줄) - 탭마다 따로 저장
	{
		const int sizes[] = { 0, 50, 100, 250, 500, 1000 };
		for (int i = 0; i < _countof(sizes); ++i)
		{
			CString s;
			if (sizes[i] == 0) s = L"전체"; else s.Format(L"%d", sizes[i]);
			m_comboPageSize.AddString(s);
			m_comboPageSize.SetItemData(i, static_cast<DWORD_PTR>(sizes[i]));
		}
		const int common = AfxGetApp()->GetProfileInt(L"Settings", L"PageSize", 250);   // 예전 (탭 공통) 값
		for (int t = 0; t < MODE_COUNT; ++t)
		{
			CString key;
			key.Format(L"PageSize%d", t);
			const int v = AfxGetApp()->GetProfileInt(L"Settings", key, common);
			bool known = false;
			for (int sz : sizes) if (sz == v) known = true;
			m_pageSizes[t] = known ? v : 250;
		}
		{
			// 배우 출연작 화면 / 제작사 영상 화면 (따로 저장)
			const struct { int ctx; LPCWSTR key; int def; } drills[] = {
				{ 1, L"ActorDrillPageSize", m_pageSizes[MODE_ACTOR] }, { 2, L"StudioDrillPageSize", m_pageSizes[MODE_STUDIO] } };
			for (const auto& d : drills)
			{
				const int v = AfxGetApp()->GetProfileInt(L"Settings", d.key, d.def);
				bool known = false;
				for (int sz : sizes) if (sz == v) known = true;
				m_drillPageSizes[d.ctx] = known ? v : 250;
			}
		}
	}
	m_editSearch.SetCueBanner(L"검색...");   // [검색] 글자 대신 안내 문구

	// 별점 선택: 마우스를 올리면 별 미리 보기, 클릭하면 확정 + 바로 저장
	m_starRating.Create(this, IDC_COMBO_RATING, 5);
	m_starRating.SetWindowPos(GetDlgItem(IDC_STATIC_RATING_LBL), 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);   // 탭 순서: 별점 라벨 다음
	m_starRating.SetColors(kBackColor, RGB(0xFF, 0xC8, 0x1E), RGB(0xE6, 0xEA, 0xEE), kTextColor);
	GetDlgItem(IDC_STATIC_RATING_LBL)->ModifyStyle(0, SS_NOTIFY);   // [별점] 라벨 클릭 → 0점으로 리셋

	// 배우 출연작 화면 위쪽 (고정): 배우 사진 + 정보 (별 · 하트도 동작)
	m_drillPhoto.Create(L"", WS_CHILD | SS_NOTIFY, CRect(0, 0, 10, 10), this, IDC_DRILL_PHOTO);
	m_drillPhoto.SetBackColor(kBackColor);
	m_drillPhoto.m_onDblClick = [this]()   // 배우 출연작 화면 위 배우 사진 더블클릭: 원본 이미지 보기 창
	{
		if (m_drillActorIdx >= 0 && m_drillActorIdx < static_cast<int>(m_lib.actors.size()))
			OpenImageViewerFile(m_drillPhoto.GetImageFile(), m_lib.actors[m_drillActorIdx].name);
	};
	// 컬렉션 영상 화면 위쪽 (고정): 커버 + 제목 · 영상 수 · 메모 (더블클릭 = 컬렉션 편집)
	m_colCover.Create(L"", WS_CHILD | SS_NOTIFY, CRect(0, 0, 10, 10), this, IDC_COL_HDR_COVER);
	m_colCover.SetBackColor(kBackColor);
	m_colCover.m_onDblClick = [this]() { OnNamedHeaderEdit(); };
	m_colInfo.Create(this, IDC_COL_HDR_INFO);
	m_colInfo.SetColors(kBackColor, kTextColor, TCOL(TC_SUB2));
	m_colInfo.m_onDblClick = [this]() { OnNamedHeaderEdit(); };
	m_colInfo.m_onSubDblClick = [this](int i)   // 제작사 영상 화면 위 하위 레이블 칸 더블클릭 → 그 레이블의 영상
	{
		if (i >= 0 && i < static_cast<int>(m_headerLabels.size()))
		{
			const CString name = m_headerLabels[i];   // 복사 (화면이 바뀌면 목록도 바뀜)
			OpenNamedTarget(name, !m_headerSubIsStudio);   // 하위 레이블 → 레이블 영상, 상위 제작사 → 제작사 영상
		}
	};
	m_drillPanel.Create(this, IDC_DRILL_PANEL);
	m_drillPanel.SetColors(kBackColor, kTextColor, TCOL(TC_SUB2));
	m_drillPanel.SetShowHistory(false);   // 출연작 화면 위 정보에는 내역(별칭 변경 이력) 없음
	m_drillPanel.SetShowMemo(false);      // 메모도 표시하지 않음
	m_drillPanel.SetShowCount(false);     // 출연 수도 표시하지 않음
	m_drillPanel.m_onRating = [this](int r)
	{
		if (m_drillActorIdx < 0 || m_drillActorIdx >= static_cast<int>(m_lib.actors.size()))
			return;
		m_lib.actors[m_drillActorIdx].rating = r;
		ScheduleSave();   // 디스크 저장은 1초 뒤 한 번 (클릭 반응 빠르게)
		m_actorGrid.Invalidate(FALSE);
		UpdateDrillHeader();
	};
	m_drillPanel.m_onFavorite = [this]() { ToggleActorFavorite(m_drillActorIdx); UpdateDrillHeader(); };

	// 배우 탭 오른쪽 아래 상세: 별을 누르면 배우 별점 저장 (카드 리본 갱신), 하트는 즐겨찾기 전환
	m_actorPanel.Create(this, IDC_ACTOR_PANEL);
	m_actorPanel.SetColors(kBackColor, kTextColor, TCOL(TC_SUB2));
	m_actorPanel.m_onRating = [this](int r)
	{
		if (m_actorInfoIdx < 0 || m_actorInfoIdx >= static_cast<int>(m_lib.actors.size()))
			return;
		m_lib.actors[m_actorInfoIdx].rating = r;
		ScheduleSave();   // 디스크 저장은 1초 뒤 한 번 (클릭 반응 빠르게)
		m_actorGrid.Invalidate(FALSE);   // 카드의 별점 리본
	};
	m_actorPanel.m_onFavorite = [this]() { ToggleActorFavorite(m_actorInfoIdx); };
	m_actorPanel.m_onStorageDblClick = [this]()
	{
		// 저장 위치 줄 더블클릭 → [저장 공간] 창 배우별 보기 (그 배우 펼침)
		if (m_actorInfoIdx >= 0 && m_actorInfoIdx < static_cast<int>(m_lib.actors.size()))
			OpenStorage(m_lib.actors[m_actorInfoIdx].name);
	};
	m_actorPanel.m_onDebutDblClick = [this]()
	{
		// 데뷔작 품번 상자 더블클릭 → 그 배우의 출연작 화면으로 들어가서 데뷔작 선택
		if (!IsActorGridMode() || m_actorInfoIdx < 0 || m_actorInfoIdx >= static_cast<int>(m_lib.actors.size()))
			return;
		const ActorInfo a = m_lib.actors[m_actorInfoIdx];
		const int item = m_lib.FindVideoOnDate(a.name, a.debut);
		if (item < 0 || m_actorSel < 0)
			return;
		DrillIntoActor(m_actorSel);
		for (size_t row = 0; row < m_view.size(); ++row)
		{
			if (m_view[row] == item)
			{
				SelectViewRow(static_cast<int>(row));
				break;
			}
		}
	};
	// 영상 상세 정보: 태그 아래 출연 배우 카드
	// 영상 상세 정보: [이미지 변경] 버튼 위 fps / 해상도
	m_mediaInfo.Create(this, IDC_MEDIA_INFO);
	m_mediaInfo.SetColors(kBackColor, TCOL(TC_SUB), TCOL(TC_BRIGHT));
	m_actorStrip.Create(this, IDC_ACTOR_STRIP);
	// 영상 스크린샷 격자 (설정에서 고르면 출연 배우 카드 자리에)
	m_detailStripMode = (AfxGetApp()->GetProfileInt(L"Settings", L"DetailStrip", 0) == 1) ? 1 : 0;
	m_mergeParts = AfxGetApp()->GetProfileInt(L"Settings", L"MergeParts", 0) != 0;
	{
		// 별점 체계 (설정 창): 0 = 1점 · 5점 만점, 1 = 0.5점 · 5점 만점, 2 = 1점 · 10점 만점 (처음에는 예전 RatingHalf 값)
		const int oldHalf = AfxGetApp()->GetProfileInt(L"Settings", L"RatingHalf", 0) != 0 ? 1 : 0;
		CStarRatingCtrl::SetRatingMode(AfxGetApp()->GetProfileInt(L"Settings", L"RatingMode", oldHalf));
	}
	CVideoLibrary::SetCensorLang(AfxGetApp()->GetProfileInt(L"Settings", L"CensorLang", 0));          // 검열 정보 표시 언어 (설정 창)
	FillCensorCombo();
	m_detailLeft = AfxGetApp()->GetProfileInt(L"Settings", L"DetailLeft", 0) != 0;

	m_detailCollapsed = AfxGetApp()->GetProfileInt(L"Settings", L"DetailCollapsed", 0) != 0;   // 상세 화면 접힘 (접기 바)
	m_shotCols = (std::max)(1, (std::min)(10, static_cast<int>(AfxGetApp()->GetProfileInt(L"Settings", L"ShotCols", 3))));
	m_shotStrip.Create(this, IDC_SHOT_STRIP);
	m_shotStrip.SetColors(kBackColor, TCOL(TC_SUB2), TCOL(TC_THUMB), kScrollColor);
	m_shotStrip.SetEmptyText(L"스크린샷 없음 (영상 폴더 안 품번_Screenshot 또는 Screenshot 폴더의 이미지)");
	m_shotStrip.SetWrap(true);
	m_shotStrip.ShowWindow(SW_HIDE);
	m_shotStrip.m_onDraw = [this](CDC* dc, int i, const CRect& rc, bool hot) { DrawShotCard(dc, i, rc, hot); };
	m_shotStrip.m_onActivate = [this](int i)   // 더블클릭: 원본 이미지 보기 창
	{
		// 여러 장 모드: 좌우 끝 < / > 로 같은 영상의 다른 스크린샷
		if (i >= 0 && i < static_cast<int>(m_shotFiles.size()) && !m_imageViewer.OpenList(this, m_shotFiles, i, true))
			AfxMessageBox(L"이미지 파일을 열 수 없습니다.", MB_ICONWARNING);
	};
	m_shotStrip.m_onTip = [this](int i) -> CString
	{
		return (i >= 0 && i < static_cast<int>(m_shotFiles.size())) ? CString(::PathFindFileNameW(m_shotFiles[i])) : CString();
	};
	m_actorStrip.SetColors(kBackColor, TCOL(TC_SUB2), TCOL(TC_THUMB), kScrollColor);
	m_actorStrip.SetEmptyText(L"출연 배우 없음");
	m_actorStrip.m_onDraw = [this](CDC* dc, int i, const CRect& rc, bool hot) { DrawStripCard(dc, i, rc, hot); };
	m_actorStrip.m_onActivate = [this](int i) { OpenActorFromStrip(i); };
	// 카드 오른쪽 위 하트: 마우스 오버 = 반투명 회색 하트, 클릭 = 즐겨찾기 지정/해제
	m_actorStrip.m_onHitPart = [this](int, const CRect& card, CPoint pt) -> int
	{
		CRect heart = StripHeartRect(card);
		heart.InflateRect(2, 2);
		return heart.PtInRect(pt) ? 1 : 0;
	};
	m_actorStrip.m_onPartClick = [this](int i, int part)
	{
		if (part != 1 || i < 0 || i >= static_cast<int>(m_stripActors.size()))
			return;
		const int idx = m_stripActors[i];
		if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
			return;
		m_lib.actors[idx].favorite = !m_lib.actors[idx].favorite;
		m_lib.Save();
		RebuildActorGrid();          // 배우 탭 정렬(즐겨찾기 먼저) 반영 + 카드 띠 다시 그림 (영상 상세 정보는 그대로)
		m_actorStrip.Invalidate(FALSE);
	};
	// 영상 상세: 품번 칸 오른쪽에 시리즈 라벨명
	m_staticCodeSeries.Create(L"", WS_CHILD | SS_OWNERDRAW, CRect(0, 0, 10, 10), this, IDC_STATIC_CODE_SERIES);   // 라벨(보통) + 설명(회색) 직접 그림
	m_staticCodeSeries.SetFont(GetFont());
	// 제작사 탭 상세: 메모 (여러 줄, 바로 편집)
	m_editNamedMemo.Create(WS_CHILD | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
		CRect(0, 0, 100, 40), this, IDC_NAMED_MEMO);
	m_editNamedMemo.SetFont(GetFont());
	m_editNamedMemo.ModifyStyleEx(0, WS_EX_CLIENTEDGE, SWP_FRAMECHANGED);
	CDarkDialogTheme::ThemeChild(m_editNamedMemo.GetSafeHwnd());   // 어두운 스크롤바
	// 영상 상세: 제작사 / 레이블 카드 (한 장)
	m_studioCardW = DX(160);   // 폭은 LayoutControls 에서 상세 칸 폭으로 맞춤
	m_studioCardH = DY(32) * 4 / 5;   // 한 줄 카드: [이미지] 이름 (DY(40) → DY(32) → 다시 20% 줄임) - 제작사 · 레이블 카드 공용
	m_studioCard.Create(this, IDC_STUDIO_CARD);
	m_studioCard.SetColors(kBackColor, TCOL(TC_SUB2), TCOL(TC_THUMB), kScrollColor);
	m_studioCard.SetCardSize(m_studioCardW, m_studioCardH, DX(4));
	m_studioCard.SetCount(1);
	m_studioCard.m_onDraw = [this](CDC* dc, int, const CRect& rc, bool hot) { DrawVideoStudioCard(dc, rc, hot); };
	m_studioCard.m_onActivate = [this](int) { if (m_curItem >= 0 && !IsItemOffline(m_curItem)) OnBnClickedPickStudio(); };   // 더블클릭: 제작사 / 레이블 변경 (선택 창)
	m_studioCard.m_onHitPart = [this](int, const CRect& card, CPoint pt) -> int
	{
		CString studio;
		m_editStudio.GetWindowText(studio);
		studio.Trim();
		if (m_curItem < 0 || IsItemOffline(m_curItem) || studio.IsEmpty())
			return 0;
		CRect x = StudioCardXRect(card);
		x.InflateRect(2, 2);
		return x.PtInRect(pt) ? 1 : 0;   // × : 제작사 비우기
	};
	m_studioCard.m_onPartClick = [this](int, int part)
	{
		if (part == 1)
			ClearStudioCard(false);
	};
	m_studioCard.m_onTip = [this](int) -> CString
	{
		if (m_curItem < 0)
			return CString();
		CString studio;
		m_editStudio.GetWindowText(studio);
		studio.Trim();
		if (studio.IsEmpty())
			return L"더블클릭: 제작사 선택";
		CString t = L"제작사: " + studio;
		const std::vector<CString> chain = m_lib.StudioParentChain(studio);
		if (!chain.empty())
		{
			CString s;
			for (size_t k = chain.size(); k-- > 0;)
				s += chain[k] + (k > 0 ? L" › " : L"");
			t += L"\n상위 제작사: " + s;
		}
		return t + L"\n더블클릭: 변경 · 오른쪽 클릭: 영상 보기";
	};
	// 영상 상세: 레이블 카드 (제작사 카드 아래 따로 한 줄 - 제작사와 레이블을 나눠 표시)
	m_labelCard.Create(this, IDC_LABEL_CARD);
	m_labelCard.SetColors(kBackColor, TCOL(TC_SUB2), TCOL(TC_THUMB), kScrollColor);
	m_labelCard.SetCardSize(m_studioCardW, m_studioCardH, DX(4));
	m_labelCard.SetCount(1);
	m_labelCard.m_onDraw = [this](CDC* dc, int, const CRect& rc, bool hot) { DrawVideoStudioCard(dc, rc, hot, true); };
	m_labelCard.m_onActivate = [](int) {};   // 레이블은 수정 불가 (품번 DB 값 - 품번 관리에서 변경, 오른쪽 클릭 메뉴)
	m_labelCard.m_onHitPart = [this](int, const CRect& card, CPoint pt) -> int
	{
		(void)card; (void)pt;
		return 0;   // 레이블은 품번 DB 값 (× 로 비우기 없음)
	};
	m_labelCard.m_onPartClick = [this](int, int part)
	{
		if (part == 1)
			ClearStudioCard(true);
	};
	m_labelCard.m_onTip = [this](int) -> CString
	{
		if (m_curItem < 0)
			return CString();
		if (!LabelRowShown())
			return L"레이블 없음 (품번 DB 에 이 품번의 레이블이 없음)\n오른쪽 클릭: 품번 관리";
		return L"레이블: " + m_labelChips.Tags()[0] + L"\n(품번 DB 의 레이블 - 여기서는 수정 불가)\n오른쪽 클릭: 영상 보기 · 품번 관리";
	};
	// 제작사 탭 상세: 하위 레이블 카드 (여러 줄, 더블클릭 = 그 레이블 영상 보기)
	m_namedLinks.Create(this, IDC_NAMED_LINKS);
	m_namedLinks.SetColors(kBackColor, TCOL(TC_SUB2));
	m_labelStrip.Create(this, IDC_LABEL_STRIP);
	m_labelStrip.SetColors(kBackColor, TCOL(TC_SUB2), TCOL(TC_THUMB), kScrollColor);
	m_labelStrip.SetWrap(true);
	m_labelStrip.SetCardSize(DX(64), DX(64) * 9 / 16 + DY(13), DX(4));
	m_labelStrip.m_onDraw = [this](CDC* dc, int i, const CRect& rc, bool hot) { DrawLabelStripCard(dc, i, rc, hot); };
	m_labelStrip.m_onActivate = [this](int i)
	{
		if (i < 0 || i >= static_cast<int>(m_stripLabels.size()))
			return;
		const int code = m_stripLabels[i];
		const bool studio = (code < 0);
		const CString name = studio ? m_lib.studios[-code - 1].name : m_lib.labelInfos[code].name;
		OpenNamedTarget(name, !studio);   // 배우 상세에서도 제작사 탭으로 이동
	};
	m_labelStrip.m_onTip = [this](int i) -> CString
	{
		if (i < 0 || i >= static_cast<int>(m_stripLabels.size()))
			return CString();
		const int code = m_stripLabels[i];
		CString t;
		if (m_stripForActor)
		{
			// 배우 상세: 그 배우의 출연 편수
			const CString name = (code < 0) ? m_lib.studios[-code - 1].name : m_lib.labelInfos[code].name;
			const int cnt = (i < static_cast<int>(m_stripCounts.size())) ? m_stripCounts[i] : 0;
			t.Format(L"%s: %s\n출연 %d편 (더블클릭: %s 영상 보기)", (code < 0) ? L"제작사" : L"레이블",
				static_cast<LPCWSTR>(name), cnt, (code < 0) ? L"제작사" : L"레이블");
		}
		else if (code < 0)
		{
			const NamedInfo& st = m_lib.studios[-code - 1];
			const CString name = st.name;
			std::vector<int> mine;
			for (size_t vi = 0; vi < m_lib.items.size(); ++vi)
				if (m_lib.items[vi].studio.CompareNoCase(name) == 0) mine.push_back(static_cast<int>(vi));
			const int cnt = CountWorks(mine);   // 분할 영상 합쳐 보기: 묶음 = 1편
			const bool child = !m_stripOwner.IsEmpty() && st.parent.CompareNoCase(m_stripOwner) == 0;   // 고른 제작사의 하위 제작사
			t.Format(L"%s: %s\n영상 %d편 (더블클릭: 제작사 영상 보기)", child ? L"하위 제작사" : L"상위 제작사", static_cast<LPCWSTR>(name), cnt);
		}
		else
		{
			const CString name = m_lib.labelInfos[code].name;
			std::vector<int> mine;
			for (size_t vi = 0; vi < m_lib.items.size(); ++vi)
				if (!m_lib.items[vi].label.IsEmpty() && m_lib.items[vi].label.CompareNoCase(name) == 0) mine.push_back(static_cast<int>(vi));
			t.Format(L"%s\n영상 %d편 (더블클릭: 레이블 영상 보기)", static_cast<LPCWSTR>(name), CountWorks(mine));
		}
		return t;
	};
	m_actorStrip.m_onTip = [this](int i) -> CString
	{
		if (i < 0 || i >= static_cast<int>(m_stripActors.size()))
			return CString();
		return m_lib.actors[m_stripActors[i]].name + L"\n(더블클릭: 배우 탭에서 보기)";
	};
	// 별점 오른쪽 물방울 카운트: 클릭 +1 / 오른쪽 클릭 → 초기화 (별점처럼 바로 저장)
	m_dropCounter.Create(this, IDC_DROP_COUNTER);
	m_dropCounter.SetWindowPos(&m_starRating, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);   // 탭 순서: 별점 다음
	m_dropCounter.SetColors(kBackColor, kTextColor, RGB(0x48, 0xAF, 0xF0));
	m_dropCounter.m_onChanged = [this](int count)
	{
		if (m_curItem < 0)
			return;
		// 카드 아래 물방울 카운트를 먼저 그리고 (DB 저장 전에 화면부터 - 저장이 1초쯤 걸려도 바로 보이게) 저장
		if (m_curItem < static_cast<int>(m_lib.items.size()) && !IsItemOffline(m_curItem))
		{
			m_lib.items[m_curItem].oCount = count;
			m_grid.Invalidate(FALSE);
			m_grid.UpdateWindow();
		}
		RelayoutDropCounter();   // 자릿수가 바뀌면 (9 → 10) 폭 · 재생 기록 자리 다시
		QuickCommitRatingCensor();   // 값만 바로 반영 (분할 영상 묶음에도 복사), 디스크 저장은 1초 뒤 한 번
	};
	// 재생 기록 (물방울 오른쪽): "▶ 12회 · 2026-11-17", 오른쪽 클릭 = 영상 메뉴 (재생 기록 지우기)
	m_playInfo.Create(L"", WS_CHILD | SS_OWNERDRAW | SS_NOTIFY, CRect(0, 0, 0, 0), this, IDC_STATIC_PLAYINFO);   // 직접 그림 (OnDrawItem): 재생 아이콘 + 횟수 + 날짜
	m_playInfo.SetFont(GetFont());
	m_starRating.m_onChanged = [this](int)
	{
		if (m_curItem < 0)
			return;
		QuickCommitRatingCensor();   // 별점만 바로 반영, 디스크 저장은 1초 뒤 한 번
	};
	// 제목 칸: 여러 줄 에디트(자동 줄바꿈, 4줄 높이) - 여러 줄 에디트는 안내 문구(Cue Banner)를 지원하지 않음
	// 영상 메모 기능 삭제: 메모 칸 / 라벨은 항상 숨김
	m_editMemo.ShowWindow(SW_HIDE);
	GetDlgItem(IDC_STATIC_MEMO_LBL)->ShowWindow(SW_HIDE);
	m_editCode.SetCueBanner(L"예: ABC-123");

	// 영상 정렬 기준 (Column 순서와 같음)
	{
		const wchar_t* const sortNames[] = { L"이름", L"제목", L"크기", L"수정일", L"별점",
		                                     L"발매일", L"배우", L"제작사", L"태그", L"경로", L"배우수", L"품번", L"레이블", L"재생 시간", L"해상도", L"재생 횟수", L"최근 재생" };   // 배우수 = 참여 배우 수 (SORT_ACTORCOUNT)
		for (const wchar_t* n : sortNames)
			m_comboSort.AddString(n);
		m_sortColumn = AfxGetApp()->GetProfileInt(L"Settings", L"SortColumn", COL_NAME);
		if (m_sortColumn < 0 || m_sortColumn >= static_cast<int>(_countof(sortNames)))
			m_sortColumn = COL_NAME;
		m_sortAsc = AfxGetApp()->GetProfileInt(L"Settings", L"SortAsc", 1) != 0;
		m_sortComboKind = 0;
		m_actorSortCol = AfxGetApp()->GetProfileInt(L"Settings", L"ActorSortColumn", 0);
		if (m_actorSortCol < 0 || m_actorSortCol > 1)
			m_actorSortCol = 0;
		m_actorSortAsc = AfxGetApp()->GetProfileInt(L"Settings", L"ActorSortAsc", 1) != 0;
		m_colSortCol = AfxGetApp()->GetProfileInt(L"Settings", L"CollectionSortColumn", 0);
		if (m_colSortCol < 0 || m_colSortCol > 1)
			m_colSortCol = 0;
		m_colSortAsc = AfxGetApp()->GetProfileInt(L"Settings", L"CollectionSortAsc", 1) != 0;
		m_tagSortCol = AfxGetApp()->GetProfileInt(L"Settings", L"TagSortColumn", 0);
		if (m_tagSortCol < 0 || m_tagSortCol > 1)
			m_tagSortCol = 0;
		m_tagSortAsc = AfxGetApp()->GetProfileInt(L"Settings", L"TagSortAsc", 1) != 0;
		m_studioSortCol = AfxGetApp()->GetProfileInt(L"Settings", L"StudioSortColumn", 0);
		if (m_studioSortCol < 0 || m_studioSortCol > 1)
			m_studioSortCol = 0;
		m_studioSortAsc = AfxGetApp()->GetProfileInt(L"Settings", L"StudioSortAsc", 1) != 0;
	}

	m_editSearch.SetCueBanner(L"이름 · 제목 · 배우(별칭) · 제작사 · 태그 · 메모 검색");
	m_searchClear.Attach(&m_editSearch);   // 검색창 안 오른쪽 ✕ (모든 탭이 같은 검색창을 씀)
	m_editActors.SetCueBanner(L"입력하면 배우 검색 (↓ 목록) · [선택...]");
	m_editVAliases.SetCueBanner(L"이 작품에서 쓴 배우 별칭 (입력 / ↓ 목록)");
	m_dateRelease.SetFormat(L"yyyy-MM-dd");
	m_editStudio.SetCueBanner(L"입력하면 제작사 검색 (↓ 목록)");
	m_editTags.SetCueBanner(L"입력하면 태그 검색 (↓ 목록) · 여러 개는 쉼표");
	SetupSuggestions();

	// 미리보기 이미지 영역
	m_preview.SetPlaceholder(L"동영상을 선택하세요.");
	m_preview.ModifyStyle(0, SS_NOTIFY);   // 마우스(더블클릭)를 받도록
	m_preview.m_onDblClick = [this]() { OpenImageViewer(); };   // 영상 상세: 원본 이미지 보기 창
	SetTimer(kPreviewHoverTimer, 60, nullptr);   // 영상 카드 마우스 오버 → 미리보기 팝업 (CheckPreviewHover)
	// 탐색기에서 이미지 파일을 끌어다 놓기 (영상 상세의 이미지 영역) - 관리자 권한으로 실행해도 받도록 메시지 허용
	DragAcceptFiles(TRUE);
	::ChangeWindowMessageFilterEx(m_hWnd, WM_DROPFILES, MSGFLT_ALLOW, nullptr);
	::ChangeWindowMessageFilterEx(m_hWnd, WM_COPYDATA, MSGFLT_ALLOW, nullptr);
	::ChangeWindowMessageFilterEx(m_hWnd, 0x0049 /* WM_COPYGLOBALDATA */, MSGFLT_ALLOW, nullptr);

	ApplyColors();

	// 분류 목록 (배우 / 스튜디오 / 태그)
	m_listCat.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);   // 줄 · 칸 구분선: 영상 [리스트]와 같음 (제작사 [리스트]에서만 보임)
	m_listCat.InsertColumn(0, L"배우", LVCFMT_LEFT, DX(60));
	m_listCat.InsertColumn(1, L"영상 수", LVCFMT_RIGHT, DX(30));
	m_listCat.InsertColumn(2, L"메모", LVCFMT_LEFT, DX(100));
	// 제작사 [리스트] 보기 (영상 [리스트]처럼 스프레드시트): 로고 + 이름 | 상위 제작사 | 영상 수 | 배우 수 | 메모
	m_listCat.InsertColumn(CC_PARENT, L"상위 제작사", LVCFMT_LEFT,  DX(80));
	m_listCat.InsertColumn(CC_ACTORS, L"배우 수",     LVCFMT_RIGHT, DX(36));
	{
		int order[] = { CC_NAME, CC_PARENT, CC_COUNT, CC_ACTORS, CC_MEMO };
		m_listCat.SetColumnOrderArray(_countof(order), order);
	}
	if (m_listFont.GetSafeHandle())
		m_listCat.SetFont(&m_listFont);   // 영상 [리스트]와 같은 글꼴 (머리글도)
	{
		// 줄 높이 = 영상 [리스트] 줄 높이, 첫 열 앞쪽에 16:9 로고 자리 (빈 작은 아이콘 목록의 폭 · 높이)
		m_catLogoH = (std::max)(36, m_listCoverH - DY(4));
		m_catLogoW = m_catLogoH * 16 / 9;
		m_catRowImages.Create(DX(3) + m_catLogoW + DX(6), m_listCoverH, ILC_COLOR32, 1, 1);
		m_listCat.SetImageList(&m_catRowImages, LVSIL_SMALL);
	}
	if (CHeaderCtrl* hdr = m_listCat.GetHeaderCtrl())
	{
		m_catListHeader.SubclassWindow(hdr->GetSafeHwnd());   // 어두운 열 머리글 (정렬 삼각형 포함)
		m_catListHeader.SetBold(true);
	}
	CDarkDialogTheme::ThemeChild(m_listCat.GetSafeHwnd());     // 어두운 선택 표시 · 스크롤바

	// 시작은 늘 홈 (아래 ShowHome) - 홈 뒤의 탭은 영상 탭 (예전의 마지막 탭 복원 Settings\ViewMode 는 없앰)
	m_mode = MODE_VIDEO;
	ApplyTabPageSize();
	UpdateModeButtons();
	UpdateCategoryHeader();

	// 탭별 확대 단계 복원
	for (int i = 0; i < 7; ++i)
	{
		CString keyName;
		keyName.Format(L"Zoom%d", i);
		const int def = (i == 4) ? m_zoom[MODE_ACTOR] : (i == 5 ? m_zoom[MODE_STUDIO] : 0);   // 출연작 / 제작사 영상 화면: 처음에는 목록 값
		m_zoom[i] = (std::max)(0, (std::min)(3, static_cast<int>(AfxGetApp()->GetProfileInt(L"Settings", keyName, def))));
	}

	// 격자 보기용 썸네일 이미지 목록 (DPI에 맞춰 크기 조정)
	{
		UINT dpi = ::GetDpiForWindow(m_hWnd);
		if (dpi == 0) dpi = 96;
		m_thumbW = MulDiv(160, dpi, 96);
		m_thumbH = MulDiv(120, dpi, 96);
		m_thumbs.Create(m_thumbW, m_thumbH, ILC_COLOR24, 64, 64);
		AddThumbnail(nullptr, L"이미지 없음");
		m_grid.Create(this, IDC_GRID, this, &m_thumbs, m_thumbW, m_thumbH);
		// 배우 출연작 화면 [연도별] 보기 + [격자] [연도별] 전환 버튼 ([◀ 배우 목록] 줄 오른쪽)
		m_actorDrillView = (AfxGetApp()->GetProfileInt(L"Settings", L"ActorDrillView", 0) == 1) ? 1 : 0;
		m_yearView.Create(this, IDC_YEAR_VIEW);
		m_yearView.SetColors(kBackColor, kTextColor, TCOL(TC_SUB2), TCOL(TC_COMBO));
		m_yearView.ShowWindow(SW_HIDE);
		m_yearView.m_onDrawCard = [this](CDC* dc, int item, const CRect& rc, bool sel)
		{
			m_cardImageOnly = true;   // 이미지만 (고정 크기 - 확대 슬라이더와 관계없음)
			const auto cit = m_yearCardColors.find(item);
			m_cardFill = (cit != m_yearCardColors.end()) ? cit->second : CLR_INVALID;   // 커버 빈 영역 = 배우 이름별 고유색
			DrawVideoCard(dc, item, rc, sel, GetFocus() == &m_yearView);
			m_cardImageOnly = false;
			m_cardFill = CLR_INVALID;
		};
		m_yearView.m_onSelect = [this](int item) { SelectViewRow(item); };
		m_yearView.m_onActivate = [this](int item) { GridActivate(item); };
		m_yearView.m_onDblClickAt = [this](int item, const CRect& card, CPoint pt)   // 스크린샷 추출 표시 더블클릭 = 멈춤 / 대기열에서 뺌
		{
			m_cardImageOnly = true;   // ShotBadgeRect: 연도별 카드 배치
			const bool handled = GridDblClick(item, card, pt);
			m_cardImageOnly = false;
			return handled;
		};
		m_yearView.m_onContext = [this](int item, CPoint pt) { if (item >= 0) ShowVideoContextMenu(item, pt); };
		m_yearView.m_onKey = [this](UINT vk) { HandleListKey(vk); };   // F5 새로고침 · Del · F2 · Space · Backspace · Ctrl+F (격자와 같게)
		{
			const wchar_t* labels[2] = { L"격자", L"연도별" };
			for (int i = 0; i < 2; ++i)
			{
				const UINT id = IDC_DRILL_VIEW_GRID + i;
				HWND h = ::CreateWindowExW(0, L"BUTTON", labels[i], WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10,
					m_hWnd, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)), AfxGetInstanceHandle(), nullptr);
				if (!h)
					continue;
				::SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(GetFont()->GetSafeHandle()), TRUE);
				if (m_drillViewBtns[i].Attach(id, this))
				{
					m_drillViewBtns[i].SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
					m_drillViewBtns[i].SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
					m_drillViewBtns[i].SetChecked(i == m_actorDrillView);
					m_drillViewBtns[i].SetSegment(i == 0 ? CDarkButton::SEG_LEFT : CDarkButton::SEG_RIGHT);   // [격자|연도별] 한 묶음
					// 글자 대신 아이콘 (가로 칸 2×2 / 달력), 마우스를 올리면 이름
					m_drillViewBtns[i].SetIcon(i == 0 ? CDarkButton::ICON_VIEW_GRID : CDarkButton::ICON_VIEW_YEAR);
					m_drillViewBtns[i].SetTooltip(labels[i]);
				}
			}
		}
		{
			// 제작사 탭: [격자] [리스트] [계층] (목록 도구줄 - 정렬 오른쪽)
			m_studioView = AfxGetApp()->GetProfileInt(L"Settings", L"StudioView", 0);
			if (m_studioView < 0 || m_studioView > 2)
				m_studioView = 0;
			const wchar_t* labels[3] = { L"격자", L"리스트", L"계층" };
			for (int i = 0; i < 3; ++i)
			{
				const UINT id = IDC_STUDIO_VIEW_GRID + i;
				HWND h = ::CreateWindowExW(0, L"BUTTON", labels[i], WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10,
					m_hWnd, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)), AfxGetInstanceHandle(), nullptr);
				if (!h)
					continue;
				::SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(GetFont()->GetSafeHandle()), TRUE);
				if (m_studioViewBtns[i].Attach(id, this))
				{
					m_studioViewBtns[i].SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
					m_studioViewBtns[i].SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
					m_studioViewBtns[i].SetChecked(i == m_studioView);
					m_studioViewBtns[i].SetSegment(i == 0 ? CDarkButton::SEG_LEFT : (i == 2 ? CDarkButton::SEG_RIGHT : CDarkButton::SEG_MIDDLE));   // [격자|리스트|계층] 한 묶음
					// 글자 대신 아이콘 (영상 탭 [격자|리스트] 와 같은 그림 + 가로 트리), 마우스를 올리면 이름
					m_studioViewBtns[i].SetIcon(i == 0 ? CDarkButton::ICON_VIEW_GRID : (i == 1 ? CDarkButton::ICON_VIEW_LIST : CDarkButton::ICON_VIEW_TREE));
					m_studioViewBtns[i].SetTooltip(labels[i]);
				}
			}
		}
		{
			// 배우 탭: [선택없음] [여성만] [남성만] 성별 거르기 (목록 도구줄 - 정렬 오른쪽)
			m_actorGender = (std::max)(0, (std::min)(2, static_cast<int>(AfxGetApp()->GetProfileInt(L"Settings", L"ActorGender", 0))));
			const wchar_t* labels[3] = { L"선택없음", L"여성만", L"남성만" };
			for (int i = 0; i < 3; ++i)
			{
				const UINT id = IDC_ACTOR_GENDER_ALL + i;
				HWND h = ::CreateWindowExW(0, L"BUTTON", labels[i], WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10,
					m_hWnd, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)), AfxGetInstanceHandle(), nullptr);
				if (!h)
					continue;
				::SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(GetFont()->GetSafeHandle()), TRUE);
				if (m_genderBtns[i].Attach(id, this))
				{
					m_genderBtns[i].SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
					m_genderBtns[i].SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
					m_genderBtns[i].SetChecked(i == m_actorGender);
					m_genderBtns[i].SetSegment(i == 0 ? CDarkButton::SEG_LEFT : (i == 2 ? CDarkButton::SEG_RIGHT : CDarkButton::SEG_MIDDLE));   // 붙은 한 묶음
					// 글자 대신 성별 기호 (♀♂ 나란히 / ♀ / ♂), 마우스를 올리면 이름
					m_genderBtns[i].SetIcon(i == 0 ? CDarkButton::ICON_SYMBOL_ALL : (i == 1 ? CDarkButton::ICON_SYMBOL_F : CDarkButton::ICON_SYMBOL_M));
					m_genderBtns[i].SetTooltip(labels[i]);
				}
			}
		}
		{
			// 배우 탭: [격자] [트리맵] 보기 방식 + 트리맵 기준 콤보 [용량 | 영상수] (목록 도구줄 - 성별 오른쪽)
			CWinApp* app = AfxGetApp();
			m_actorView = (app->GetProfileInt(L"Settings", L"ActorViewMode", 0) == 1) ? 1 : 0;
			m_treemapBasis = (app->GetProfileInt(L"Settings", L"TreemapBasis", 0) == 1) ? 1 : 0;
			const wchar_t* labels[2] = { L"격자", L"트리맵 차트" };
			for (int i = 0; i < 2; ++i)
			{
				const UINT id = IDC_ACTOR_VIEW_GRID + i;
				HWND h = ::CreateWindowExW(0, L"BUTTON", labels[i], WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10,
					m_hWnd, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)), AfxGetInstanceHandle(), nullptr);
				if (!h)
					continue;
				::SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(GetFont()->GetSafeHandle()), TRUE);
				if (m_actorViewBtns[i].Attach(id, this))
				{
					m_actorViewBtns[i].SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
					m_actorViewBtns[i].SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
					m_actorViewBtns[i].SetChecked(i == m_actorView);
					m_actorViewBtns[i].SetSegment(i == 0 ? CDarkButton::SEG_LEFT : CDarkButton::SEG_RIGHT);   // [격자|트리맵] 한 묶음
					m_actorViewBtns[i].SetIcon(i == 0 ? CDarkButton::ICON_VIEW_GRID : CDarkButton::ICON_VIEW_TREEMAP);
					m_actorViewBtns[i].SetTooltip(labels[i]);
				}
			}
			if (m_comboTmBasis.GetSafeHwnd())
			{
				m_comboTmBasis.ResetContent();
				m_comboTmBasis.AddString(L"용량");
				m_comboTmBasis.AddString(L"영상수");
				m_comboTmBasis.SetCurSel(m_treemapBasis);
			}
		}
		{
			// 영상 탭: [격자] [리스트] 보기 방식 (목록 도구줄 - 정렬 오른쪽, [가로|세로] 앞)
			// 영상 탭: [격자] [리스트] [패키지] (예전 값: VideoList = 리스트, VideoPortrait = 격자 세로 → 패키지)
			// 화면별 (배우 출연작 · 제작사 · 태그 영상의 예전 [가로|세로] 값: 세로 → 패키지)
			CWinApp* app = AfxGetApp();
			static const wchar_t* vkeys[5] = { L"VideoViewMode", L"VideoViewModeActor", L"VideoViewModeStudio", L"VideoViewModeTag", L"VideoViewModeCollection" };
			static const wchar_t* oldPortrait[5] = { L"VideoPortrait", L"VideoPortraitActor", L"VideoPortraitStudio", L"VideoPortraitTag", nullptr };
			for (int s = 0; s < 5; ++s)
			{
				int vm = static_cast<int>(app->GetProfileInt(L"Settings", vkeys[s], -1));
				if (vm == 4 && s != 2)
					vm = 0;   // [레이블] 은 제작사 · 레이블 영상 화면만
				if (vm < 0 || vm > 4)
				{
					vm = (oldPortrait[s] && app->GetProfileInt(L"Settings", oldPortrait[s], 0) == 1) ? 2 : 0;
					if (s == 0 && app->GetProfileInt(L"Settings", L"VideoList", 0) == 1)
						vm = 1;
				}
				m_videoView[s] = vm;
			}
			const wchar_t* labels[5] = { L"격자", L"리스트", L"패키지", L"월 모드", L"레이블" };
			static const UINT modeIds[5] = { IDC_VIDEO_MODE_GRID, IDC_VIDEO_MODE_LIST, IDC_VIDEO_MODE_PACKAGE, IDC_VIDEO_MODE_WALL, IDC_VIDEO_MODE_LABEL };
			static const int modeIcons[5] = { CDarkButton::ICON_VIEW_GRID, CDarkButton::ICON_VIEW_LIST, CDarkButton::ICON_VIEW_PACKAGE, CDarkButton::ICON_VIEW_WALL, CDarkButton::ICON_VIEW_LABEL };
			for (int i = 0; i < 5; ++i)
			{
				const UINT id = modeIds[i];
				HWND h = ::CreateWindowExW(0, L"BUTTON", labels[i], WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10,
					m_hWnd, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)), AfxGetInstanceHandle(), nullptr);
				if (!h)
					continue;
				::SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(GetFont()->GetSafeHandle()), TRUE);
				if (m_videoModeBtns[i].Attach(id, this))
				{
					m_videoModeBtns[i].SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
					m_videoModeBtns[i].SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
					m_videoModeBtns[i].SetChecked(i == m_videoView[0]);   // 화면이 바뀌면 UpdateLeftPane 이 그 화면 값으로
					m_videoModeBtns[i].SetSegment(i == 0 ? CDarkButton::SEG_LEFT : (i >= 3 ? CDarkButton::SEG_RIGHT : CDarkButton::SEG_MIDDLE));   // [격자|리스트|패키지|월 모드(|레이블)] 한 묶음 - 월 모드는 레이블이 보이면 가운데 (UpdateLeftPane)
					// 글자 대신 아이콘 (가로 칸 2×2 / 썸네일 + 줄 / 세로 케이스 / 3×3 + 재생), 마우스를 올리면 이름
					m_videoModeBtns[i].SetIcon(modeIcons[i]);
					m_videoModeBtns[i].SetTooltip(labels[i]);
				}
			}
		}
		{
			// 영상 탭: [가로] [세로] 격자 (목록 도구줄 - 정렬 오른쪽)
			static const wchar_t* pkeys[4] = { L"VideoPortrait", L"VideoPortraitActor", L"VideoPortraitStudio", L"VideoPortraitTag" };
			for (int s = 0; s < 4; ++s)
				m_videoPortrait[s] = AfxGetApp()->GetProfileInt(L"Settings", pkeys[s], 0) == 1;
			const wchar_t* labels[2] = { L"가로", L"세로" };
			for (int i = 0; i < 2; ++i)
			{
				const UINT id = IDC_VIDEO_VIEW_H + i;
				HWND h = ::CreateWindowExW(0, L"BUTTON", labels[i], WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10,
					m_hWnd, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)), AfxGetInstanceHandle(), nullptr);
				if (!h)
					continue;
				::SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(GetFont()->GetSafeHandle()), TRUE);
				if (m_videoViewBtns[i].Attach(id, this))
				{
					m_videoViewBtns[i].SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
					m_videoViewBtns[i].SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
					m_videoViewBtns[i].SetChecked((i == 1) == m_videoPortrait[0]);   // 화면이 바뀌면 UpdateLeftPane 이 그 화면 값으로
					m_videoViewBtns[i].SetSegment(i == 0 ? CDarkButton::SEG_LEFT : CDarkButton::SEG_RIGHT);   // [가로|세로] 한 묶음
				}
			}
		}
		{
			// 영상 탭: [장르숨김] [전체] (목록 도구줄) + 태그 칩 줄 (도구줄 아래)
			m_genreShow[0] = AfxGetApp()->GetProfileInt(L"Settings", L"GenreBar", 0) == 1;
			m_genreShow[1] = AfxGetApp()->GetProfileInt(L"Settings", L"GenreBarActor", 0) == 1;
			m_genreShow[2] = AfxGetApp()->GetProfileInt(L"Settings", L"GenreBarStudio", 0) == 1;
			const wchar_t* labels[2] = { L"장르숨김", L"전체" };
			for (int i = 0; i < 2; ++i)
			{
				const UINT id = IDC_GENRE_HIDE + i;
				HWND h = ::CreateWindowExW(0, L"BUTTON", labels[i], WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10,
					m_hWnd, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)), AfxGetInstanceHandle(), nullptr);
				if (!h)
					continue;
				::SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(GetFont()->GetSafeHandle()), TRUE);
				if (m_genreBtns[i].Attach(id, this))
				{
					m_genreBtns[i].SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
					m_genreBtns[i].SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
					m_genreBtns[i].SetChecked((i == 1) == m_genreShow[0]);   // 화면이 바뀌면 UpdateLeftPane 이 그 화면 값으로
					m_genreBtns[i].SetSegment(i == 0 ? CDarkButton::SEG_LEFT : CDarkButton::SEG_RIGHT);   // [장르숨김|전체] 한 묶음
					// 글자 대신 아이콘 (빗금 꼬리표 / 꼬리표), 마우스를 올리면 이름
					m_genreBtns[i].SetIcon(i == 0 ? CDarkButton::ICON_GENRE_OFF : CDarkButton::ICON_GENRE_ON);
					m_genreBtns[i].SetTooltip(labels[i]);
				}
			}
			// 영상 상세: 품번 칸 오른쪽 [복사] 버튼 (아이콘만)
			if (HWND hc = ::CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10,
				m_hWnd, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(IDC_BTN_COPYCODE)), AfxGetInstanceHandle(), nullptr))
			{
				::SendMessageW(hc, WM_SETFONT, reinterpret_cast<WPARAM>(GetFont()->GetSafeHandle()), TRUE);
				if (m_btnCopyCode.Attach(IDC_BTN_COPYCODE, this))
				{
					m_btnCopyCode.SetColors(TCOL(TC_COMBO), RGB(255, 255, 255), kBackColor);
					m_btnCopyCode.SetIcon(CDarkButton::ICON_COPY);
				}
			}
			// 상세 화면 접기 바 (격자와 상세 화면 사이, 세로로 길게)
			if (HWND hb = ::CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 10, 10,
				m_hWnd, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(IDC_DETAIL_BAR)), AfxGetInstanceHandle(), nullptr))
			{
				::SendMessageW(hb, WM_SETFONT, reinterpret_cast<WPARAM>(GetFont()->GetSafeHandle()), TRUE);
				if (m_detailBar.Attach(IDC_DETAIL_BAR, this))
				{
					m_detailBar.SetColors(TCOL(TC_COMBO), TCOL(TC_SUB2), kBackColor);
					UpdateDetailBar();
				}
			}
			m_genreBar.Create(this, IDC_GENRE_CHIPS);
			m_genreBar.SetFontPtr(GetFont());
			m_genreBar.m_onSelect = [this](const CString& tag)
			{
				const int s = GenreSlot();
				if (s < 0)
					return;
				m_genreSel[s] = tag;
				CurPageRef() = 0;   // 첫 페이지부터
				ApplyFilter();
				m_grid.ScrollToTop();
			};
		}
		m_actorOwner.dlg = this;
		m_actorGrid.Create(this, IDC_ACTOR_GRID, &m_actorOwner, &m_thumbs, m_thumbW, m_thumbH);
		if (m_treemap.Create(&m_actorGrid, IDC_TREEMAP))   // 배우 [트리맵] 차트: 배우 격자의 자식 (도구줄 아래 전체)
		{
			m_treemap.SetColors(kBackColor, RGB(255, 255, 255));
			m_treemap.SetEmptyText(L"표시할 배우가 없습니다.");
			m_treemap.m_onClick = [this](int row) { if (row >= 0) SelectActorRow(row); };
			m_treemap.m_onActivate = [this](int row) { if (row >= 0) DrillIntoActor(row); };
			m_treemap.m_formatValue = [this](double v) -> CString
			{
				if (m_treemapBasis == 0)
					return FormatSize(static_cast<ULONGLONG>(v));
				CString s;
				s.Format(L"%.0f편", v);
				return s;
			};
		}
		SetupActorCards();   // 배우 탭: 세로 사진 카드
		m_catOwner.dlg = this;
		m_catGrid.Create(this, IDC_CAT_GRID, &m_catOwner, &m_thumbs, m_thumbW, m_thumbH);
		// 제작사 [계층] 보기: 제작사 격자의 자식 (도구줄 아래 전체)
		if (m_studioTree.Create(&m_catGrid, IDC_STUDIO_TREE))
		{
			m_studioTree.SetColors(kBackColor, TCOL(TC_BORDER), kTextColor);
			m_studioTree.SetEmptyText(L"표시할 제작사가 없습니다.");
			m_studioTree.ShowWindow(SW_HIDE);
			m_studioTree.m_onDrawNode = [this](CDC* dc, int row, const CRect& rc, bool sel, bool hot) { DrawStudioTreeNode(dc, row, rc, sel, hot); };
			m_studioTree.m_onSelect = [this](int row) { if (row >= 0) m_catOwner.GridSetSel(row); };
			m_studioTree.m_onActivate = [this](int row) { if (row >= 0) DrillIntoCategory(row); };
			m_studioTree.m_onContext = [this](int row, CPoint pt) { ShowStudioTreeMenu(row, pt); };
			m_studioTree.m_onKey = [this](UINT vk) { HandleCatKey(vk); };
			// 체크 칸 (격자 카드와 같은 왼쪽 위 자리)
			m_studioTree.m_onCheckHit = [this](int row, const CRect& rc, CPoint pt) -> bool
			{
				if (!CatChecksEnabled() || row < 0 || row >= static_cast<int>(m_catRows.size()))
					return false;
				const int kind = m_catRows[row].kind;
				if (kind != CAT_VALUE && kind != CAT_LABEL)
					return false;
				if (CheckKeyDown())
					return true;   // Ctrl + 클릭 = 노드 어디를 눌러도 체크
				CRect check = ActorCheckRect(rc);
				check.InflateRect(3, 3);
				return check.PtInRect(pt) != FALSE;
			};
			m_studioTree.m_onCheck = [this](int row) { ToggleCatCheck(row); };
			SetupActorCards();   // 노드 크기 (확대 단계)
		}

		// 확대 슬라이더 (4단계)
		m_zoomSlider.Create(this, IDC_ZOOM_SLIDER, 4);
		m_zoomSlider.SetColors(kBackColor, kButtonColor, TCOL(TC_BORDER), TCOL(TC_SUB2));
		m_zoomSlider.SetPos(m_zoom[ZoomSlot()]);
		m_zoomSlider.m_onChanged = [this](int pos) { OnZoomChanged(pos); };

		// 태그 칩 입력 (예전 태그 입력 칸 / [선택...] 버튼 자리)
		m_tagChips.Create(this, IDC_TAG_CHIPS);
		m_tagChips.SetColors(kEditColor, TCOL(TC_LIGHT), TCOL(TC_DARK), TCOL(TC_SUB), kTextColor);
		m_tagChips.m_edit.SetColors(kEditColor, kTextColor, kButtonColor, TCOL(TC_HINT));
		m_tagChips.m_edit.Setup([this](std::vector<SuggestItem>& out)
		{
			for (const NamedInfo& n : m_lib.tagInfos)
			{
				bool used = false;   // 이미 붙은 태그는 후보에서 뺌
				for (const CString& tg : m_tagChips.Tags())
					if (tg.CompareNoCase(n.name) == 0) { used = true; break; }
				if (!used)
				{
					out.push_back({ n.name, n.name });
					for (const CString& alt : CVideoLibrary::SplitLines(n.subName))   // 다른 이름으로 입력해도 그 태그
						out.push_back({ alt + L"\t" + n.name + L"의 다른 이름", n.name });
					if (!n.nameEn.IsEmpty())
						out.push_back({ n.nameEn + L"\t" + n.name, n.name });   // 영어 · 일본어 이름으로 입력해도 그 태그
					if (!n.nameJa.IsEmpty())
						out.push_back({ n.nameJa + L"\t" + n.name, n.name });
				}
			}
		}, false);
		m_tagChips.m_onChanged = [this]()
		{
			// 칩 → 숨긴 태그 칸 (EN_CHANGE 로 변경 표시) - 새로 넣은 태그도 가나다 순 자리로, 다른 이름은 태그 이름으로
			std::vector<CString> sorted;
			for (const CString& t : m_tagChips.Tags())
			{
				const int n = m_lib.FindNamed(LIST_TAG, t);
				const CString name = (n >= 0) ? m_lib.tagInfos[n].name : t;
				if (std::find_if(sorted.begin(), sorted.end(), [&](const CString& o) { return o.CompareNoCase(name) == 0; }) == sorted.end())
					sorted.push_back(name);
			}
			SortTagsKo(sorted);
			if (sorted != m_tagChips.Tags())
				m_tagChips.SetTags(sorted);
			m_syncingTags = true;
			m_editTags.SetWindowText(CVideoLibrary::JoinList(sorted));
			m_syncingTags = false;
		};
		m_tagChips.m_onDropDown = [this]() { OnBnClickedPickTags(); };
		// [폴더 관리] 버튼 위에 마우스 → 등록 폴더 목록 팝업, 벗어나면 닫음
		m_folderPopup.CreatePopup(this);
		m_folderPopup.m_back = TCOL(TC_COMBO);
		m_folderPopup.m_onDraw = [this](CDC* dc, const CRect& rc) { DrawFolderPopup(dc, rc); };
		m_darkButtons[0].m_onHover = [this](bool in) { if (in) ShowFolderPopup(); else m_folderPopup.Hide(); };   // [0] = IDC_BTN_ADDFOLDER
		// 태그 칩 위에 마우스 → 그 태그 카드 팝업 (태그 탭 카드와 같은 모양), 벗어나면 닫음
		m_tagPopup.CreatePopup(this);
		m_tagPopup.m_back = kBackColor;
		m_tagPopup.m_onDraw = [this](CDC* dc, const CRect& rc) { DrawTagPopupCard(dc, rc, m_tagPopupName); };
		m_tagChips.m_onChipHover = [this](int index, const CRect& chipScreen)
		{
			if (index < 0 || index >= static_cast<int>(m_tagChips.Tags().size()))
			{
				m_tagPopup.Hide();
				return;
			}
			m_tagPopupName = m_tagChips.Tags()[index];
			// 태그 탭 카드 크기 (영상 카드 폭의 75%)
			const int w = m_vcardW * 3 / 4;
			const int h = m_cardPad * 2 + (w - m_cardPad * 2) * 9 / 16 + m_cardPad + m_cardLineB + m_cardPad / 2 + 1 + m_cardPad + m_cardLine + m_cardPad;
			m_tagPopup.ShowNear(chipScreen, CSize(w + 2, h + 2));
		};
		m_tagChips.m_onHeightChanged = [this]()
		{
			CRect client;
			GetClientRect(&client);
			LayoutControls(client.Width(), client.Height());
		};
		GetDlgItem(IDC_EDIT_TAGS)->ShowWindow(SW_HIDE);
		GetDlgItem(IDC_BTN_PICKTAGS)->ShowWindow(SW_HIDE);

		// 배우 칩 입력 (태그와 같은 모양, 이름 뒤에 별칭을 회색으로)
		m_actorChips.Create(this, IDC_ACTOR_CHIPS);
		m_actorChips.SetColors(kEditColor, TCOL(TC_LIGHT), TCOL(TC_DARK), TCOL(TC_SUB), kTextColor);
		m_actorChips.m_edit.SetColors(kEditColor, kTextColor, kButtonColor, TCOL(TC_HINT));
		m_actorChips.m_edit.SetCueBanner(L"배우 입력 (↓ 목록)");
		// 배우 + 별칭 병합: 칩 이름은 이 작품에서 고른 별칭(없으면 배우 이름), 회색은 대표 이름
		m_actorChips.m_displayText = [this](const CString& tag) { return ActorChipDisplay(tag); };
		// 배우 역할: 주연 = 금색, 조연 = 하늘색, 단역 = 연두, 카메오 = 연보라, 알 수 없음 = 지금 칩 색
		m_actorChips.m_chipBackOf = [this](const CString& tag) -> COLORREF { return RoleChipColor(ActorChipRole(tag)); };
		// 배우 칩 왼쪽: 성별 기호 (♀ 분홍 / ♂ 파랑 / ⚧ ⚥ ⚲ - 배우 카드와 같은 색, 성별 미지정이면 없음)
		m_actorChips.m_iconWidth = [this](const CString& tag, int h) -> int
		{
			CString sym;
			COLORREF col = 0;
			return ActorChipGender(tag, sym, col) ? (std::max)(10, h) : 0;   // 칩 높이만큼 정사각형
		};
		m_actorChips.m_drawIcon = [this](CDC* dc, const CString& tag, const CRect& rc)
		{
			CString sym;
			COLORREF col = 0;
			if (!ActorChipGender(tag, sym, col))
				return;
			// 칸을 꽉 채워 굵게: ♀ / ♂ 는 선으로 직접 그림 (원 + 십자 / 원 + 화살표), 나머지는 칸 높이 크기의 굵은 글자
			EnsureGdiPlus();
			Gdiplus::Graphics g(dc->GetSafeHdc());
			g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
			g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
			const Gdiplus::Color gc(255, GetRValue(col), GetGValue(col), GetBValue(col));
			const float s = static_cast<float>((std::min)(rc.Width(), rc.Height())) * 0.9f;   // 칸의 90% (가운데)
			const float x0 = rc.left + (rc.Width() - s) / 2.0f, y0 = rc.top + (rc.Height() - s) / 2.0f;
			const float w = (std::max)(1.6f, s * 0.14f);   // 선 굵기
			Gdiplus::Pen pen(gc, w);
			pen.SetStartCap(Gdiplus::LineCapRound);
			pen.SetEndCap(Gdiplus::LineCapRound);
			if (sym == L"\x2640")   // ♀: 위 원 + 아래 십자
			{
				const float d = s * 0.56f;
				const float cx = x0 + s / 2.0f;
				g.DrawEllipse(&pen, cx - d / 2.0f, y0 + w / 2.0f, d, d);
				const float top = y0 + w / 2.0f + d, bottom = y0 + s - w / 2.0f;
				g.DrawLine(&pen, cx, top, cx, bottom);
				const float cy = top + (bottom - top) * 0.45f, half = s * 0.2f;
				g.DrawLine(&pen, cx - half, cy, cx + half, cy);
			}
			else if (sym == L"\x2642")   // ♂: 왼쪽 아래 원 + 오른쪽 위 화살표
			{
				const float d = s * 0.6f;
				const float ex = x0 + w / 2.0f, ey = y0 + s - w / 2.0f - d;
				g.DrawEllipse(&pen, ex, ey, d, d);
				const float r = d / 2.0f, ccx = ex + r, ccy = ey + r;
				const float k = 0.7071f;   // 45도
				const float sx = ccx + r * k, sy = ccy - r * k;               // 원 위 오른쪽
				const float tx = x0 + s - w / 2.0f, ty = y0 + w / 2.0f;     // 화살 끝 (오른쪽 위 모서리)
				g.DrawLine(&pen, sx, sy, tx, ty);
				const float a = s * 0.3f;   // 화살촉 길이
				g.DrawLine(&pen, tx - a, ty, tx, ty);
				g.DrawLine(&pen, tx, ty, tx, ty + a);
			}
			else
			{
				Gdiplus::FontFamily family(L"Segoe UI Symbol");
				Gdiplus::Font font(&family, s, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
				Gdiplus::StringFormat fmt;
				fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
				fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
				Gdiplus::SolidBrush br(gc);
				g.DrawString(sym, -1, &font, Gdiplus::RectF(x0 - s * 0.25f, y0 - s * 0.25f, s * 1.5f, s * 1.5f), &fmt, &br);
			}
		};
		// 칩 메뉴(이름/별칭 고르기)는 오른쪽 클릭 (OnContextMenu), 왼쪽 클릭은 메뉴 없음
		m_actorChips.m_onChipDblClick = [this](int index)   // 더블클릭: 배우 탭에서 그 배우로 이동
		{
			m_actorPopup.Hide();
			if (index < 0 || index >= static_cast<int>(m_actorChips.Tags().size()))
				return;
			const int ai = m_lib.FindActorByAnyName(m_actorChips.Tags()[index]);
			if (ai >= 0)
				GoToActor(ai);
		};
		// 배우 칩 위에 마우스 → 그 배우 카드 팝업 (배우 탭 카드와 같은 모양), 벗어나면 닫음 (DB 에 없는 배우는 표시 안 함)
		m_actorPopup.CreatePopup(this);
		m_actorPopup.m_back = kBackColor;
		m_actorPopup.m_onDraw = [this](CDC* dc, const CRect& rc)
		{
			CRect card = rc;
			card.DeflateRect(1, 1);
			DrawActorCardFor(dc, m_actorPopupIdx, card, false, false, false, false);   // 아래 출연 수 영역 없이
		};
		m_wallOverlay.m_onDraw = [this](CDC* dc, const CRect& rc) { DrawWallOverlay(dc, rc); };   // [월 모드] 칸 위 글자
		m_gridPartOverlay.m_onDraw = [this](CDC* dc, const CRect&) { DrawGridHoverOverlay(dc); };   // [격자] 미리보기 위 파트 칸 · 체크 칸
		// 영상 카드 아래 배우 수 → 출연 배우 카드 팝업 (출연 배우 카드 모양, 좌우로)
		m_castPopup.CreatePopup(this);
		// [패키지] 카드 마우스 오버: [격자] 영상 카드 팝업 (패키지 카드 가운데에 겹쳐서)
		m_pkgPopup.CreatePopup(this);
		m_pkgPopup.ModifyStyle(0, WS_CLIPCHILDREN);   // 다시 그려도(0.25초마다) 미리보기(자식 창) 위는 덮지 않음 - 재생 중 깜빡임 방지
		m_pkgPopup.m_back = kBackColor;
		m_pkgPopup.m_fadeMs = 160;   // 부드럽게 나타남
		m_pkgPopup.m_interactive = true;   // 마우스를 받음: 클릭 = 고르기(분할 영상은 파트), 더블클릭 = 재생, 오른쪽 클릭 = 메뉴, 휠 = 격자 스크롤
		m_pkgPopup.m_onMouse = [this](UINT msg, CPoint pt) { OnPkgPopupMouse(msg, pt); };
		m_pkgPopup.m_onWheel = [this](WPARAM wp, LPARAM lp) { if (m_grid.GetSafeHwnd()) m_grid.SendMessage(WM_MOUSEWHEEL, wp, lp); };
		m_pkgPartOverlay.m_onDraw = [this](CDC* dc, const CRect& rc)   // 팝업 카드 커버 위 파트 칸 (미리보기 위에도)
		{
			if (m_pkgHoverG >= 0 && m_pkgPartHot >= 0)
				DrawWallPartZones(dc, m_pkgHoverG, rc, m_pkgPartHot);
		};
		m_pkgPopup.m_onDraw = [this](CDC* dc, const CRect& rc)
		{
			const int row = (m_pkgHoverG >= 0) ? GridRowOf(m_pkgHoverG) : -1;
			if (row < 0 || row >= static_cast<int>(m_view.size()))
				return;
			const bool oldImageOnly = m_cardImageOnly, oldPortrait = m_coverPortrait;
			m_cardImageOnly = false;   // [격자] 카드 모양 (이미지 + 제목 · 발매일 · 메모 · 집계)
			m_coverPortrait = false;
			m_popupCardDraw = true;
			DrawVideoCard(dc, row, rc, GridGetSel() == m_pkgHoverG, true);   // 고른 카드면 선택 테두리
			m_popupCardDraw = false;
			m_cardImageOnly = oldImageOnly;
			m_coverPortrait = oldPortrait;
		};
		m_castPopup.m_back = kBackColor;
		m_castPopup.m_fadeMs = 120;   // 부드럽게 나타남 (출연 배우 카드 · 태그 칩 팝업)
		m_castPopup.m_onDraw = [this](CDC* dc, const CRect& rc)
		{
			if (m_castKind == 2)
			{
				DrawListTagChips(dc, rc, m_castTags);   // 태그 칩 (모두 보이는 크기로 띄움)
				return;
			}
			// 카드들 (테두리 없이, 사진 + 이름만), 못 그린 배우가 있으면 맨 끝에 "+N"
			const int pad = DX(5), gap = DX(4);
			int x = rc.left + pad;
			const int y = rc.top + pad;
			for (int ai : m_castActors)
			{
				DrawCastCard(dc, ai, CRect(x, y, x + m_stripCardW, y + CastCardH()));
				x += m_stripCardW + gap;
			}
			if (m_castMore > 0)
			{
				CString more;
				more.Format(L"+%d", m_castMore);
				CRect mr(x, y, x + DX(28), y + CastCardH());
				dc->SetBkMode(TRANSPARENT);
				dc->SetTextColor(TCOL(TC_SUB2));
				CFont* of = dc->SelectObject(GetFont());
				TextFB::DrawFmt(dc, more, mr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
				dc->SelectObject(of);
			}
		};
		m_actorChips.m_onChipHover = [this](int index, const CRect& chipScreen)
		{
			const int idx = (index >= 0 && index < static_cast<int>(m_actorChips.Tags().size()))
				? m_lib.FindActorByAnyName(m_actorChips.Tags()[index]) : -1;
			if (idx < 0)
			{
				m_actorPopup.Hide();
				return;
			}
			if (idx != m_actorPopupIdx)
			{
				m_actorPopupIdx = idx;
				m_actorPopup.Invalidate(FALSE);
			}
			m_actorPopup.ShowNear(chipScreen, CSize(m_cardW + 2, m_cardH - ActorCardCountsH() + 2));   // 배우 탭 카드 크기 (지금 확대 단계 기준, 출연 수 영역 뺌)
		};
		m_actorChips.m_edit.Setup([this](std::vector<SuggestItem>& out)
		{
			// 이미 붙은 배우(이름 또는 별칭으로)는 후보에서 뺌
			std::set<int> used;
			for (const CString& n : m_actorChips.Tags())
			{
				const int idx = m_lib.FindActorByAnyName(n);
				if (idx >= 0) used.insert(idx);
			}
			for (size_t i = 0; i < m_lib.actors.size(); ++i)
			{
				if (used.count(static_cast<int>(i)))
					continue;
				const ActorInfo& a = m_lib.actors[i];
				out.push_back({ a.name, a.name });
				for (const CString& al : CVideoLibrary::SplitList(a.aliases))
					out.push_back({ al + L"\t" + a.name + L"의 별칭", al });
			}
		}, false);
		m_actorChips.m_onChanged = [this]()
		{
			// 칩 → 숨긴 배우 칸 (EN_CHANGE 로 변경 표시)
			CString oldActors;
			m_editActors.GetWindowText(oldActors);
			const CString newActors = CVideoLibrary::JoinList(m_actorChips.Tags());
			m_syncingActors = true;
			m_editActors.SetWindowText(newActors);
			m_syncingActors = false;
			ApplyDefaultAliases(oldActors, newActors);
		};
		m_actorChips.m_onDropDown = [this]() { OnBnClickedPickActors(); };
		m_actorChips.m_onHeightChanged = m_tagChips.m_onHeightChanged;
		GetDlgItem(IDC_EDIT_ACTORS)->ShowWindow(SW_HIDE);
		GetDlgItem(IDC_BTN_PICKACTORS)->ShowWindow(SW_HIDE);

		// 스튜디오 칩 입력 (배우 선택과 같은 모양, 스튜디오는 하나만 - 새로 고르면 바뀜)
		m_studioChips.Create(this, IDC_STUDIO_CHIPS);
		m_studioChips.SetColors(kEditColor, TCOL(TC_LIGHT), TCOL(TC_DARK), TCOL(TC_SUB), kTextColor);
		m_studioChips.m_edit.SetColors(kEditColor, kTextColor, kButtonColor, TCOL(TC_HINT));
		m_studioChips.m_edit.SetCueBanner(L"제작사 입력 (↓ 목록)");
		m_studioChips.m_edit.Setup([this](std::vector<SuggestItem>& out)
		{
			const CString cur = m_studioChips.Tags().empty() ? CString() : m_studioChips.Tags()[0];
			for (const NamedInfo& n : m_lib.studios)
			{
				if (n.name.CompareNoCase(cur) == 0)   // 지금 스튜디오는 후보에서 뺌
					continue;
				// 서브이름이 있으면 오른쪽에 회색으로, 서브이름으로 입력해도 찾아짐 (고르면 스튜디오 이름)
				const std::vector<CString> subs = CVideoLibrary::SplitLines(n.subName);   // 서브이름 여러 개 (줄바꿈 구분)
				CString subShown;
				for (const CString& sub : subs) { if (!subShown.IsEmpty()) subShown += L" / "; subShown += sub; }
				out.push_back({ subShown.IsEmpty() ? n.name : (n.name + L"\t" + subShown), n.name });
				for (const CString& sub : subs)
					out.push_back({ sub + L"\t" + n.name + L"의 서브이름", n.name });
			}
			// 레이블도 후보로 (고르면 레이블 + 상위 제작사, 화면은 [레이블] 줄로 바뀜)
			for (const NamedInfo& lb : m_lib.labelInfos)
			{
				const bool hasParent = m_lib.FindNamed(LIST_STUDIO, lb.parent) >= 0;
				out.push_back({ lb.name + L"\t레이블" + (hasParent ? L" · " + lb.parent : CString()), lb.name });
			}
		}, false);
		m_studioChips.m_onChanged = [this]()
		{
			// 하나만: 새로 추가하면 마지막 것만 남김 → 숨긴 스튜디오 칸 (EN_CHANGE 로 변경 표시)
			std::vector<CString> tags = m_studioChips.Tags();
			if (tags.size() > 1)
			{
				tags.erase(tags.begin(), tags.end() - 1);
				m_studioChips.SetTags(tags);
			}
			// 제작사 칸에 레이블을 넣으면 → 레이블 칩 + 상위 제작사 (상위가 없으면 제작사는 빈칸)
			if (!tags.empty() && m_lib.FindStudioLoose(tags[0]) < 0)
			{
				const int li = m_lib.FindLabelLoose(tags[0]);
				if (li >= 0 && m_labelChips.GetSafeHwnd())
				{
					m_labelChips.SetTags({ m_lib.labelInfos[li].name });
					const int owner = m_lib.FindNamed(LIST_STUDIO, m_lib.labelInfos[li].parent);
					tags.clear();
					if (owner >= 0)
						tags.push_back(m_lib.studios[owner].name);
					m_studioChips.SetTags(tags);
					m_syncingStudio = true;
					m_editStudio.SetWindowText(tags.empty() ? CString() : tags[0]);
					m_syncingStudio = false;
					OnDetailsChanged();
					RelayoutIfLabelRowChanged(true);
					return;
				}
			}
			m_syncingStudio = true;
			m_editStudio.SetWindowText(tags.empty() ? CString() : tags[0]);
			m_syncingStudio = false;
			// (레이블 개편: 레이블은 품번 DB 값이라 제작사를 바꿔도 비우지 않음)
			// 시리즈가 다른 제작사의 시리즈면 비움 (다른 제작사 레이블의 시리즈도 - 저장할 때 그 레이블이 다시 채워지지 않게)
			if (m_seriesChips.GetSafeHwnd() && !m_seriesChips.Tags().empty())
			{
				const CString sr = m_seriesChips.Tags()[0];
				const int newStudio = tags.empty() ? -1 : m_lib.FindStudioLoose(tags[0]);
				const int ss = m_lib.FindStudioOfSeries(sr);
				bool clear = (ss >= 0 && (tags.empty() || newStudio != ss));
				const int sl = m_lib.FindLabelOfSeries(sr);
				if (!clear && sl >= 0)
				{
					const int owner = m_lib.FindNamed(LIST_STUDIO, m_lib.labelInfos[sl].parent);
					if (owner >= 0 && (tags.empty() || newStudio != owner))
						clear = true;
				}
				if (clear)
					m_seriesChips.SetTags({});
			}
			RelayoutIfLabelRowChanged(true);
		};
		// 스튜디오 이미지가 있으면 칩 이름 왼쪽에 (비율 유지, 칩 높이에 맞춤, 너무 넓은 로고는 높이의 3배까지)
		m_studioChips.m_iconWidth = [this](const CString& tag, int h) -> int
		{
			const int n = m_lib.FindNamed(LIST_STUDIO, tag);
			Gdiplus::Bitmap* logo = (n >= 0) ? GetStudioLogo(m_lib.studios[n].image) : nullptr;
			if (!logo || logo->GetWidth() == 0 || logo->GetHeight() == 0 || h <= 0)
				return 0;
			const double w = h * static_cast<double>(logo->GetWidth()) / logo->GetHeight();
			return (std::max)(h / 2, (std::min)(h * 3, static_cast<int>(w + 0.5)));
		};
		m_studioChips.m_drawIcon = [this](CDC* dc, const CString& tag, const CRect& rc)
		{
			const int n = m_lib.FindNamed(LIST_STUDIO, tag);
			Gdiplus::Bitmap* logo = (n >= 0) ? GetStudioLogo(m_lib.studios[n].image) : nullptr;
			if (!logo || logo->GetWidth() == 0 || logo->GetHeight() == 0 || rc.Width() <= 0 || rc.Height() <= 0)
				return;
			const double lw = logo->GetWidth(), lh = logo->GetHeight();
			const double scale = (std::min)(rc.Width() / lw, rc.Height() / lh);
			const int w = (std::max)(1, static_cast<int>(lw * scale));
			const int h = (std::max)(1, static_cast<int>(lh * scale));
			const int x = rc.left + (rc.Width() - w) / 2;
			const int y = rc.top + (rc.Height() - h) / 2;
			Gdiplus::Graphics g(dc->GetSafeHdc());
			g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
			g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
			g.DrawImage(logo, Gdiplus::Rect(x, y, w, h), 0, 0, static_cast<INT>(lw), static_cast<INT>(lh), Gdiplus::UnitPixel);
		};
		m_studioChips.m_onDropDown = [this]() { OnBnClickedPickStudio(); };
		m_studioChips.m_onHeightChanged = m_tagChips.m_onHeightChanged;
		GetDlgItem(IDC_EDIT_STUDIO)->ShowWindow(SW_HIDE);
		GetDlgItem(IDC_BTN_PICKSTUDIO)->ShowWindow(SW_HIDE);

		// 레이블 칩 입력 (스튜디오 하위, 하나만): 후보는 지금 스튜디오의 레이블 먼저, 그다음 다른 스튜디오의 레이블 (오른쪽에 스튜디오 이름)
		m_labelChips.Create(this, IDC_LABEL_CHIPS);
		m_labelChips.SetColors(kEditColor, TCOL(TC_LIGHT), TCOL(TC_DARK), TCOL(TC_SUB), kTextColor);
		m_labelChips.m_edit.SetColors(kEditColor, kTextColor, kButtonColor, TCOL(TC_HINT));
		m_labelChips.m_edit.SetCueBanner(L"레이블 입력 (↓ 목록)");
		m_labelChips.m_edit.Setup([this](std::vector<SuggestItem>& out)
		{
			CString studio;
			m_editStudio.GetWindowText(studio);
			studio.Trim();
			const int sn = studio.IsEmpty() ? -1 : m_lib.FindStudioLoose(studio);
			const CString cur = m_labelChips.Tags().empty() ? CString() : m_labelChips.Tags()[0];
			auto addFrom = [&](int i)
			{
				const NamedInfo& n = m_lib.studios[i];
				for (const CString& l : m_lib.LabelNamesOf(n.name))
					if (l.CompareNoCase(cur) != 0)
						out.push_back({ l + L"\t" + n.name, l });
			};
			if (sn >= 0)
				addFrom(sn);
			for (size_t i = 0; i < m_lib.studios.size(); ++i)
				if (static_cast<int>(i) != sn)
					addFrom(static_cast<int>(i));
			for (const NamedInfo& lb : m_lib.labelInfos)   // 상위 제작사가 없는 레이블
				if (m_lib.FindNamed(LIST_STUDIO, lb.parent) < 0 && lb.name.CompareNoCase(cur) != 0)
					out.push_back({ lb.name + L"\t상위 없음", lb.name });
		}, false);
		m_labelChips.m_onChanged = [this]()
		{
			// 하나만: 새로 추가하면 마지막 것만 남김
			std::vector<CString> tags = m_labelChips.Tags();
			if (tags.size() > 1)
			{
				tags.erase(tags.begin(), tags.end() - 1);
				m_labelChips.SetTags(tags);
			}
			// 스튜디오가 비어 있거나 지금 스튜디오의 레이블이 아니면 → 그 레이블을 가진 스튜디오로
			if (!tags.empty())
			{
				CString studio;
				m_editStudio.GetWindowText(studio);
				studio.Trim();
				const int sn = studio.IsEmpty() ? -1 : m_lib.FindStudioLoose(studio);
				bool has = false;
				if (sn >= 0)
					for (const CString& l : m_lib.LabelNamesOf(m_lib.studios[sn].name))
						if (l.CompareNoCase(tags[0]) == 0) { has = true; break; }
				if (!has)
				{
					const int owner = m_lib.FindStudioByLabel(tags[0]);
					if (owner >= 0 && owner != sn)
						m_editStudio.SetWindowText(m_lib.studios[owner].name);   // EN_CHANGE → 스튜디오 칩도 갱신
				}
			}
			// 시리즈가 다른 레이블의 시리즈면 비움
			if (m_seriesChips.GetSafeHwnd() && !m_seriesChips.Tags().empty())
			{
				const int sl = m_lib.FindLabelOfSeries(m_seriesChips.Tags()[0]);
				if (sl >= 0 && (tags.empty() || m_lib.FindLabel(tags[0]) != sl))
					m_seriesChips.SetTags({});
			}
			OnDetailsChanged();
			RelayoutIfLabelRowChanged(true);   // 레이블을 넣거나 빼면 [제작사] / [레이블] 줄 전환
		};
		m_labelChips.m_onDropDown = [this]() { m_labelChips.m_edit.ShowAll(); };
		// 레이블 이미지가 있으면 칩 이름 왼쪽에 (제작사 칩과 같은 방식)
		m_labelChips.m_iconWidth = [this](const CString& tag, int h) -> int
		{
			const int n = m_lib.FindLabel(tag);
			Gdiplus::Bitmap* logo = (n >= 0) ? GetStudioLogo(m_lib.labelInfos[n].image) : nullptr;
			if (!logo || logo->GetWidth() == 0 || logo->GetHeight() == 0 || h <= 0)
				return 0;
			const double w = h * static_cast<double>(logo->GetWidth()) / logo->GetHeight();
			return (std::max)(h / 2, (std::min)(h * 3, static_cast<int>(w + 0.5)));
		};
		m_labelChips.m_drawIcon = [this](CDC* dc, const CString& tag, const CRect& rc)
		{
			const int n = m_lib.FindLabel(tag);
			Gdiplus::Bitmap* logo = (n >= 0) ? GetStudioLogo(m_lib.labelInfos[n].image) : nullptr;
			if (!logo || logo->GetWidth() == 0 || logo->GetHeight() == 0 || rc.Width() <= 0 || rc.Height() <= 0)
				return;
			const double lw = logo->GetWidth(), lh = logo->GetHeight();
			const double scale = (std::min)(rc.Width() / lw, rc.Height() / lh);
			const int w = (std::max)(1, static_cast<int>(lw * scale));
			const int h = (std::max)(1, static_cast<int>(lh * scale));
			const int x = rc.left + (rc.Width() - w) / 2;
			const int y = rc.top + (rc.Height() - h) / 2;
			Gdiplus::Graphics g(dc->GetSafeHdc());
			g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
			g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
			g.DrawImage(logo, Gdiplus::Rect(x, y, w, h), 0, 0, static_cast<INT>(lw), static_cast<INT>(lh), Gdiplus::UnitPixel);
		};
		m_labelChips.m_onHeightChanged = m_tagChips.m_onHeightChanged;

		// 시리즈 칩 입력 (레이블 하위, 하나만): 후보는 지금 레이블의 시리즈 먼저, 그다음 다른 시리즈 (오른쪽에 레이블 이름)
		m_seriesChips.Create(this, IDC_SERIES_CHIPS);
		m_seriesChips.ShowWindow(SW_HIDE);                    // 영상 상세에는 표시하지 않음 (값 보관용)
		m_editSeries.SetCueBanner(L"시리즈");
		m_seriesChips.SetColors(kEditColor, TCOL(TC_LIGHT), TCOL(TC_DARK), TCOL(TC_SUB), kTextColor);
		m_seriesChips.m_edit.SetColors(kEditColor, kTextColor, kButtonColor, TCOL(TC_HINT));
		m_seriesChips.m_edit.SetCueBanner(L"시리즈 입력 (↓ 목록)");
		m_seriesChips.m_edit.Setup([this](std::vector<SuggestItem>& out)
		{
			const CString lbName = m_labelChips.Tags().empty() ? CString() : m_labelChips.Tags()[0];
			const int cl = lbName.IsEmpty() ? -1 : m_lib.FindLabel(lbName);
			const CString cur = m_seriesChips.Tags().empty() ? CString() : m_seriesChips.Tags()[0];
			std::set<CString> used;
			auto push = [&](const CString& s, const CString& owner)
			{
				CString k = s;
				k.MakeLower();
				if (s.CompareNoCase(cur) == 0 || !used.insert(k).second)
					return;
				out.push_back({ owner.IsEmpty() ? s : (s + L"\t" + owner), s });
			};
			if (cl >= 0)
				for (const CString& s : CVideoLibrary::SeriesNames(m_lib.labelInfos[cl].series))
					push(s, m_lib.labelInfos[cl].name);
			// 그다음 지금 제작사의 시리즈
			CString studio;
			m_editStudio.GetWindowText(studio);
			studio.Trim();
			const int cs = studio.IsEmpty() ? -1 : m_lib.FindStudioLoose(studio);
			if (cs >= 0)
				for (const CString& s : CVideoLibrary::SeriesNames(m_lib.studios[cs].series))
					push(s, m_lib.studios[cs].name);
			for (const CString& s : m_lib.AllSeries())
			{
				const int li = m_lib.FindLabelOfSeries(s);
				const int si = (li < 0) ? m_lib.FindStudioOfSeries(s) : -1;
				push(s, li >= 0 ? m_lib.labelInfos[li].name : (si >= 0 ? m_lib.studios[si].name : CString()));
			}
		}, false);
		m_seriesChips.m_onChanged = [this]()
		{
			// 하나만: 새로 추가하면 마지막 것만 남김
			std::vector<CString> tags = m_seriesChips.Tags();
			if (tags.size() > 1)
			{
				tags.erase(tags.begin(), tags.end() - 1);
				m_seriesChips.SetTags(tags);
			}
			// 레이블이 비어 있거나 다른 레이블이면 → 그 시리즈를 가진 레이블로 (레이블의 상위 제작사도)
			if (!tags.empty())
			{
				const int li = m_lib.FindLabelOfSeries(tags[0]);
				const CString curLabel = m_labelChips.Tags().empty() ? CString() : m_labelChips.Tags()[0];
				if (li >= 0 && (curLabel.IsEmpty() || m_lib.FindLabel(curLabel) != li))
				{
					m_labelChips.SetTags({ m_lib.labelInfos[li].name });
					const int owner = m_lib.FindNamed(LIST_STUDIO, m_lib.labelInfos[li].parent);
					if (owner >= 0)
					{
						CString studio;
						m_editStudio.GetWindowText(studio);
						if (studio.CompareNoCase(m_lib.studios[owner].name) != 0)
							m_editStudio.SetWindowText(m_lib.studios[owner].name);   // EN_CHANGE → 제작사 칩도 갱신
					}
				}
				else if (li < 0)
				{
					// 제작사의 시리즈: 제작사가 다르면 그 제작사로 (지금 레이블이 다른 제작사 소속이면 레이블은 비움)
					const int sn = m_lib.FindStudioOfSeries(tags[0]);
					CString studio;
					m_editStudio.GetWindowText(studio);
					studio.Trim();
					if (sn >= 0 && m_lib.FindStudioLoose(studio) != sn)
					{
						m_editStudio.SetWindowText(m_lib.studios[sn].name);
						if (!curLabel.IsEmpty())
						{
							const int lo = m_lib.FindStudioByLabel(curLabel);
							if (lo >= 0 && lo != sn)
								m_labelChips.SetTags({});
						}
					}
				}
			}
			OnDetailsChanged();
		};
		m_seriesChips.m_onDropDown = [this]() { m_seriesChips.m_edit.ShowAll(); };
		m_seriesChips.m_onHeightChanged = m_tagChips.m_onHeightChanged;

		ApplyDetailFonts();   // 영상 상세 글자 컨트롤: 기본 글꼴 + 1pt
		// [별칭] 줄은 배우 칩에 합침 (값은 숨긴 별칭 칸에 보관)
		GetDlgItem(IDC_STATIC_VALIASES_LBL)->ShowWindow(SW_HIDE);
		GetDlgItem(IDC_EDIT_VALIASES)->ShowWindow(SW_HIDE);
		GetDlgItem(IDC_BTN_PICKVALIASES)->ShowWindow(SW_HIDE);
	}

	// 시작할 때마다 기존 DB 백업 (DB 폴더\backup, 최근 10개, 바뀐 것이 없으면 건너뜀)
	CVideoLibrary::BackupDbFiles(10);

	// 이전 실행이 비정상 종료되어 반영하지 못한 작업 DB 가 남아 있으면 물어봄
	if (CVideoLibrary::HasLeftoverWorkDb())
	{
		const int r = AfxMessageBox(L"이전 실행에서 DB 에 반영하지 못한 변경 내용(library.work.vmdb)이 남아 있습니다.\n\n"
			L"[예] 남은 변경 내용을 DB 에 반영하고 시작\n[아니요] 남은 변경 내용을 버리고 기존 DB 로 시작",
			MB_YESNO | MB_ICONQUESTION);
		if (r == IDYES)
		{
			if (!CVideoLibrary::ApplyLeftoverWorkDb())
				AfxMessageBox(L"남은 변경 내용을 반영하지 못했습니다. 기존 DB 로 시작합니다.", MB_ICONWARNING);
		}
		else
			CVideoLibrary::DiscardWorkDb();
	}
	m_lib.m_onSaved = [this]() { UpdateApplyDbButton(); };

	// 라이브러리 불러오기
	const bool haveLibrary = m_lib.Load();
	CMediaInfoLabel::LoadDiskCache(CVideoLibrary::GetDataDir() + L"\\mediainfo.vmdb");   // 영상 해상도 · 재생 시간 캐시 (카드마다 파일을 열지 않게)
	// DB 버전 확인: 저장한 프로그램 버전이 지금과 다르면 원본 DB 백업 후 변환 (변환 후 저장하면 지금 버전으로 기록)
	bool dbConverted = false;
	CString dbConvertNote;
	if (haveLibrary && !m_lib.DbBroken())
	{
		const CString dbVer = m_lib.DbVersion();
		const CString appVer = CVideoLibrary::AppVersion();
		if (dbVer != appVer)
		{
			const CString shownVer = dbVer.IsEmpty() ? CString(L"(기록 없음)") : dbVer;
			CString backup;
			bool doConvert = true;
			if (!CVideoLibrary::BackupDataFile(dbVer, backup))
			{
				doConvert = AfxMessageBox(L"DB 버전이 달라 변환하기 전에 백업을 만들지 못했습니다.\n\n" + backup +
					L"\n\n백업 없이 변환할까요? (아니요 = 변환하지 않고 시작)", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
				backup.Empty();
			}
			if (CVideoLibrary::CompareVersions(dbVer, appVer) > 0)
			{
				// 더 새 버전 프로그램이 저장한 DB: 변환하지 않음 (이 버전으로 저장하면 새 버전의 정보가 빠질 수 있음)
				AfxMessageBox(L"이 DB 는 더 새 버전(" + dbVer + L")의 프로그램이 저장했습니다. 지금 버전은 " + appVer + L" 입니다.\n\n" +
					(backup.IsEmpty() ? CString() : L"원본 DB 를 백업했습니다:\n" + backup + L"\n\n") +
					L"이 버전에서 저장하면 새 버전에서 추가된 정보가 빠질 수 있습니다.", MB_ICONWARNING);
				doConvert = false;
			}
			if (doConvert)
				m_lib.ConvertDb(dbVer);
			dbConverted = true;   // 변환 여부와 관계없이 저장해서 지금 버전으로 기록
			dbConvertNote.Format(L"DB 버전 %s → %s %s", static_cast<LPCWSTR>(shownVer), static_cast<LPCWSTR>(appVer),
				doConvert ? L"변환" : L"(변환 안 함)");
			if (!backup.IsEmpty())
				dbConvertNote += L", 백업: " + CString(::PathFindFileNameW(backup));
		}
	}
	{
		// 배우 칸의 별칭 표기 → 배우 이름 + 참여 별칭
		const bool va = m_lib.NormalizeAllVideoActors();
		// 기존 데이터의 배우/스튜디오/태그 이름을 각 목록으로 옮김
		const bool a = m_lib.SyncActorsFromVideos() || va;
		// 레이블 개편: 예전 레이블(제작사 하위) → 품번 DB 의 레이블 (한 번만 - 원본 DB 백업 후)
		bool lbl = false;
		if (haveLibrary && !m_lib.DbBroken())
		{
			bool need = !m_lib.labelInfos.empty();
			for (const VideoItem& v : m_lib.items)
				if (!v.label.IsEmpty()) { need = true; break; }
			if (need)
			{
				// 안내 창 · 백업은 처음 한 번만 (레지스트리 Settings\LabelMigrated) - 그 뒤에 남은 레이블 값이 있으면 조용히 옮김
				const bool first = AfxGetApp()->GetProfileInt(L"Settings", L"LabelMigrated", 0) == 0;
				CString backup;
				if (first)
					CVideoLibrary::BackupDataFile(m_lib.DbVersion() + L"_label", backup);
				CString report;
				lbl = m_lib.MigrateLabelsToSeries(&report);
				if (lbl && first)
				{
					if (!backup.IsEmpty())
						report += L"\n\n원본 DB 백업: " + backup;
					AfxMessageBox(report, MB_ICONINFORMATION);
				}
			}
			AfxGetApp()->WriteProfileInt(L"Settings", L"LabelMigrated", 1);   // 다음부터 안내 창 없음
		}
		const bool n = m_lib.SyncNamedFromVideos() || lbl;
		// 품번이 빈 영상은 파일 / 영상 폴더 이름에서 찾아 채움
		const bool codes = m_lib.FillMissingCodes() > 0;
		// 분할 파일(ABC-123_1 / _2 …)은 같은 정보를 사용: 묶음마다 빈 정보를 서로 채움
		const bool parts = m_lib.UnifyPartGroups() > 0;
		// 예전에 원본 경로로 등록한 이미지를 DB 폴더(images)의 복사본으로 교체
		bool img = m_lib.MigrateImagesToStore();
		// Image 폴더의 예전 암호화 이미지(.vmimg) → 평문 사본으로 풀어 연결 (DB 를 정상적으로 읽었을 때만, 원래 파일은 지우지 않음)
		if (haveLibrary && !m_lib.DbBroken())
			img = m_lib.DecryptImageStore() || img;
		// 경로가 바뀐(옮기거나 이름을 바꾼) 영상 파일을 기존 정보에 다시 연결
		m_startupRelinked = RelinkOnStartupWithProgress();   // 오래 걸리면 진행 창 (파일 확인 · 폴더 스캔은 백그라운드)
		if (a || n || img || codes || parts || dbConverted || m_startupRelinked > 0 || m_lib.LoadedPlainText())   // 예전 평문 DB 는 바로 암호화해서 다시 저장
		{
			m_lib.Save();
		}
		if (m_lib.DbBroken())
			AfxMessageBox(L"DB 파일을 복호화하지 못했습니다 (손상되었거나 다른 프로그램 버전의 키).\n"
				L"기존 DB 를 보호하기 위해 이번 실행에서는 DB 를 저장하지 않습니다.", MB_ICONERROR);
		// 교체/삭제되어 더 이상 쓰이지 않는 복사본 정리 (DB를 정상적으로 읽은 경우에만)
		if (haveLibrary && !m_lib.DbBroken())
			m_lib.CleanupImageStore();
	}
	UpdateApplyDbButton();   // 시작 때 정리하며 저장했으면 활성
	RebuildCategories();

	// 목록 / 격자 표시 복원
	m_showCardMedia = AfxGetApp()->GetProfileInt(L"Settings", L"CardMediaInfo", 1) != 0;   // 영상 카드 해상도 · 재생 시간 (설정 창)
	const bool grid = AfxGetApp()->GetProfileInt(L"Settings", L"GridView", 0) != 0;
	CheckRadioButton(IDC_RADIO_LISTVIEW, IDC_RADIO_GRIDVIEW, grid ? IDC_RADIO_GRIDVIEW : IDC_RADIO_LISTVIEW);
	SetGridView(grid);

	m_layoutReady = true;
	RestoreWindowPlacement();   // 지난번 창 크기/위치/최대화 상태
	CRect client;
	GetClientRect(&client);
	LayoutControls(client.Width(), client.Height());

	ShowDetails(-1);
	ApplyFilter();
	UpdateSortArrows();
	UpdateSortUI();
	if (IsActorGridMode())
		UpdateStatus();
	else if (IsCategoryListMode())
		ShowNamedInfo(-1);

	// 홈 화면 (맨 왼쪽 [홈] 버튼) - 스크롤바보다 먼저 만듦 (CreateScrollBars 가 직접 그린 스크롤바를 겹쳐 놓음)
	if (m_homeView.Create(this, IDC_HOME_VIEW))
	{
		m_homeView.m_onDrawCover = [this](CDC* dc, int item, const CRect& rc, int mode)
		{
			bool loading = false;
			const bool oldPortrait = m_coverPortrait;
			m_coverFill = (mode == CHomeView::COVER_FILL);           // 큰 이미지 배너: 폭 가득 (넘치는 위아래는 자름)
			m_coverPortrait = (mode == CHomeView::COVER_PORTRAIT);   // 패키지 모양 카드: 세로 커버 (영상 [패키지] 보기와 같음)
			CBitmap* bmp = GetVideoCover(item, rc.Width(), rc.Height(), &loading);
			m_coverFill = false;
			m_coverPortrait = oldPortrait;
			if (bmp)
			{
				CDC mem;
				mem.CreateCompatibleDC(dc);
				CBitmap* old = mem.SelectObject(bmp);
				dc->BitBlt(rc.left, rc.top, rc.Width(), rc.Height(), &mem, 0, 0, SRCCOPY);
				mem.SelectObject(old);
			}
			else
			{
				dc->FillSolidRect(rc, kThumbBackColor);   // 읽는 중 (점 세 개 물결) · 커버 없음
				if (loading)
				{
					VectorIcon::LoadingDots(dc, rc, RGB(0xA8, 0xB4, 0xBC));
					NoteCoverLoading(item);
				}
				else
					VectorIcon::Movie(dc, rc, TCOL(TC_SUB), 0.4);
			}
		};
		m_homeView.m_onPlay = [this](int item) { PlayFromHome(item); };
		m_homeView.m_onDetail = [this](int item)
		{
			if (item >= 0 && item < static_cast<int>(m_lib.items.size()))
				GoToVideoPath(m_lib.items[item].path);
		};
		m_homeView.m_onNextHero = [this]()
		{
			PickHomeHero(true);
			m_homeView.SetHero(MakeHomeHero(m_homeHero));
			m_homeView.SetHeroPreview(HomeHeroPreviewFile());
		};
		m_homeView.m_onContext = [this](int item, CPoint pt) { HomeContextMenu(item, pt); };
		m_homeView.m_onRefresh = [this]() { BuildHomeData(false); };
		m_homeView.m_onResMark = [this](int item, CString& res, CString& grade) -> bool
		{
			// 배너 발매일 오른쪽 해상도 마크: 영상 카드와 같은 값 (설정에서 해상도 표시를 끄면 없음, 읽는 중이면 다 읽은 뒤 OnCardMediaReady 가 다시 그림)
			if (!m_showCardMedia || item < 0 || item >= static_cast<int>(m_lib.items.size()))
				return false;
			const CMediaInfoLabel::Info* mi = CardMediaInfo(m_lib.items[item].path);
			if (!mi || !mi->ok)
				return false;
			grade = CMediaInfoLabel::GradeText(mi->width, mi->height, &res);
			return !grade.IsEmpty();
		};
		m_homeView.m_onCensorMark = [this](int item, CString& name, COLORREF& color) -> bool
		{
			// 배너 해상도 마크 오른쪽 검열 정보: 영상 카드와 같은 이름(설정 창의 검열 정보 언어) · 색, 해당없음이면 없음
			if (item < 0 || item >= static_cast<int>(m_lib.items.size()))
				return false;
			const VideoItem& v = m_lib.items[item];
			if (v.pending || v.censor <= 0)
				return false;
			name = CVideoLibrary::CensorName(v.censor);
			color = CensorColor(v.censor);
			return !name.IsEmpty() && color != CLR_DEFAULT;
		};
		m_homeView.m_onStudioLogo = [this](int item) -> Gdiplus::Bitmap*
		{
			// 배너 버튼 오른쪽: 레이블 이미지 (없으면 제작사 이미지) - 영상 카드 커버 위 표시와 같은 순서
			if (item < 0 || item >= static_cast<int>(m_lib.items.size()))
				return nullptr;
			const VideoItem& v = m_lib.items[item];
			CString label = v.label, studio = v.studio;
			label.Trim();
			studio.Trim();
			Gdiplus::Bitmap* logo = label.IsEmpty() ? nullptr : GetStudioLogo(m_lib.LabelImage(label));
			if (!logo && !studio.IsEmpty())
			{
				const int n = m_lib.FindNamed(LIST_STUDIO, studio);
				logo = (n >= 0) ? GetStudioLogo(m_lib.studios[n].image) : nullptr;
			}
			return logo;
		};
		// 패키지 모양 팝업 카드: 영상 [패키지] 팝업과 같은 [격자] 영상 카드 - 폭 1.6배 (지금 영상 탭 확대 단계의 [격자] 카드 폭 × 1.6, 커버 16:9 도 같이, 글자 크기 · 줄 수는 그대로)
		m_homeView.m_onPopupMetrics = [this](CSize& size, int& coverH) -> bool
		{
			if (m_vcardW <= 0 || m_vcardH <= 0)
				return false;
			const int w = m_vcardW * 8 / 5;   // 1.6배 (예전 2배에서 20% 줄임)
			coverH = w * 9 / 16;
			size = CSize(w, m_vcardH - m_vcardImgH + coverH);   // 글자 영역 높이는 [격자] 카드 그대로
			return true;
		};
		m_homeView.m_onPopupReady = [this](int item) -> bool
		{
			// 팝업 카드([격자] 카드 1.6배 폭)의 커버: 그릴 때와 같은 크기로 (없으면 읽기 시작)
			if (item < 0 || item >= static_cast<int>(m_lib.items.size()) || m_vcardW <= 0)
				return true;
			const int w = m_vcardW * 8 / 5;
			const bool oldPortrait = m_coverPortrait;
			m_coverPortrait = false;
			m_coverFill = false;
			bool loading = false;
			CBitmap* bmp = GetVideoCover(item, w, w * 9 / 16, &loading);
			m_coverPortrait = oldPortrait;
			return bmp != nullptr || !loading;   // 읽었음 · 커버 없음 = 준비됨
		};
		m_homeView.m_onDrawPartZones = [this](CDC* dc, const CRect& rc, int n, int hot, int sel) { DrawPartZoneCells(dc, rc, n, hot, sel); };
		m_homeView.m_onDrawPopupCoverOverlay = [this](CDC* dc, int item, const CRect& rc) { DrawHomePopupCoverOverlay(dc, item, rc); };
		m_homeView.m_onDrawPopupCard = [this](CDC* dc, int item, const std::vector<int>& parts, const CRect& rc, bool selected)
		{
			const bool oldImageOnly = m_cardImageOnly, oldPortrait = m_coverPortrait;
			m_cardImageOnly = false;   // [격자] 카드 모양 (이미지 + 품번 · 발매일 · 제목 · 집계)
			m_coverPortrait = false;
			m_popupCardDraw = true;
			m_popupHomeHost = true;
			const int oldImgH = m_vcardImgH;
			m_vcardImgH = rc.Width() * 9 / 16;   // 넓힌 카드의 커버 높이 (그리는 동안만)
			dc->FillSolidRect(rc, kBackColor);
			m_drawParts = &parts;   // 분할 영상: 재생 시간 = 파트들 합
			DrawVideoCardAt(dc, -1, item, rc, selected, true);
			m_drawParts = nullptr;
			if (!selected)
			{
				// 가장자리 1px 밝은 테두리 (그림자와 함께 아래 화면과 구분 - 고르면 카드의 선택 테두리)
				CBrush edge(RGB(0x5A, 0x5E, 0x66));
				dc->FrameRect(rc, &edge);
			}
			m_vcardImgH = oldImgH;
			m_popupHomeHost = false;
			m_popupCardDraw = false;
			m_cardImageOnly = oldImageOnly;
			m_coverPortrait = oldPortrait;
		};
		m_homeView.m_onPreviewFile = [this](int item) -> CString
		{
			if (item < 0 || item >= static_cast<int>(m_lib.items.size()) || IsItemOffline(item))
				return CString();
			const CString file = PreviewFileOf(item);
			return ::PathFileExistsW(file) ? file : CString();
		};
	}

	CreateDetailPane();   // 영상 상세 칸을 부품 창 안으로 (만든 컨트롤이 다 있은 뒤)
	CreateCatPane();      // 카드 목록 칸(제작사 · 태그 · 컬렉션)도 부품 창 안으로
	CreateActorPane();    // 배우 목록 칸(배우 탭)도
	CreateVideoPane();    // 영상 목록 칸(영상 격자 · 리스트 · 연도별)도
	CreateScrollBars();
	if (m_homeView.GetSafeHwnd())
		ShowHome(true);   // 시작하면 늘 홈 화면

	if (m_startupRelinked > 0 || m_startupRelinkSkipped || !dbConvertNote.IsEmpty())
	{
		CString note;
		if (m_startupRelinked > 0)
			note.Format(L"경로가 바뀐 영상 파일 %d개를 기존 정보에 다시 연결했습니다.", m_startupRelinked);
		if (m_startupRelinkSkipped)
			note += (note.IsEmpty() ? CString() : CString(L"  ")) + L"시작할 때 영상 파일 확인을 건너뛰었습니다 ([새로고침]으로 다시 확인할 수 있습니다).";
		if (!dbConvertNote.IsEmpty())
			note += (note.IsEmpty() ? CString() : CString(L"  ")) + dbConvertNote;
		m_staticStatus.SetWindowText(note);
	}
	DarkEdge::AttachAll(GetSafeHwnd());   // 에디트 테두리를 어두운 색으로 (나중에 만든 칸 포함, 도구줄 칸은 격자 안으로 옮겨도 그대로)
	return TRUE;
}

// ---------------------------------------------------------------------------
// 레이아웃

BOOL CRuliTissueDlg::OnDeviceChange(UINT nEventType, DWORD_PTR dwData)
{
	// USB · 외장 하드를 꽂거나 빼면: 이동식 디스크 폴더의 연결 상태와 드라이브 문자를 다시 확인
	if ((nEventType == DBT_DEVICEARRIVAL || nEventType == DBT_DEVICEREMOVECOMPLETE) && dwData &&
		reinterpret_cast<const DEV_BROADCAST_HDR*>(dwData)->dbch_devicetype == DBT_DEVTYP_VOLUME && !m_lib.removableFolders.empty())
	{
		CommitDetails();
		if (nEventType == DBT_DEVICEARRIVAL)
			ForgetFailedMediaInfo();   // 연결 안 된 상태에서 읽지 못한 해상도 · 재생 시간을 다시 읽게
		const int keepIdx = m_curItem;   // 항목 순서는 그대로, 경로만 바뀜
		if (m_lib.RemapRemovableDrives() > 0)   // 다른 문자로 연결됨 → 경로 바뀜
		{
			m_lib.Save();
			ResetThumbnails();
			ApplyFilter();
			if (keepIdx >= 0 && keepIdx < static_cast<int>(m_lib.items.size()))
				SelectPath(m_lib.items[keepIdx].path);
		}
		if (m_grid.GetSafeHwnd())
			m_grid.Invalidate(FALSE);   // 카드의 "이동식 디스크 (연결 안 됨)" 표시
		if (m_curItem >= 0)
			ShowDetails(m_curItem);   // 연결 / 해제에 따라 상세 수정 가능 여부 다시 적용
	}
	return CDialogEx::OnDeviceChange(nEventType, dwData);
}

// ---------------------------------------------------------------------------
// 목록 / 필터 / 정렬

int CRuliTissueDlg::GetSelectedRow() const
{
	return m_list.GetNextItem(-1, LVNI_SELECTED);
}

int CRuliTissueDlg::GetSelectedItem() const
{
	const int row = GetSelectedRow();
	if (row < 0 || row >= static_cast<int>(m_view.size()))
		return -1;
	return m_view[row];
}

bool CRuliTissueDlg::IsItemOffline(int idx) const
{
	// 연결 해제된 이동식 디스크의 영상: DB 삭제 말고는 수정 불가 (상세 · 오른쪽 클릭 메뉴)
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
		return false;
	bool online = true;
	return m_lib.IsRemovableItem(m_lib.items[idx].path, &online) && !online;
}

void CRuliTissueDlg::BeginLibraryChange()
{
	// 항목 인덱스가 바뀌기 전에 목록과 상세 표시를 비웁니다.
	CommitDetails();
	m_list.SetItemState(-1, 0, LVIS_SELECTED | LVIS_FOCUSED);
	m_view.clear();
	BuildMergedView(false);
	m_list.SetItemCountEx(0);
	m_grid.Refresh();
	ShowDetails(-1);
	MarkCategoriesDirty();
}

void CRuliTissueDlg::ApplyFilter()
{
	CString keepPath;
	if (m_curItem >= 0 && m_curItem < static_cast<int>(m_lib.items.size()))
		keepPath = m_lib.items[m_curItem].path;

	CString query;
	m_editSearch.GetWindowText(query);
	query.Trim();
	query.MakeLower();

	// 공백으로 구분된 검색어는 모두 포함해야 일치 (AND)
	std::vector<CString> terms;
	int pos = 0;
	CString token = query.Tokenize(L" ", pos);
	while (!token.IsEmpty())
	{
		terms.push_back(token);
		token = query.Tokenize(L" ", pos);
	}

	const int minRating = 0;   // 별점 거르기 콤보는 없앰 (늘 전체) - 예전: 콤보 선택 × 2 (반 별 단위)

	// 배우 이름/별칭 어느 것으로도 검색되도록: 영상의 배우 표기(이름 또는 별칭, 소문자) → 이름, 별칭
	std::map<CString, CString> aliasMap;
	if (!terms.empty())
	{
		for (const ActorInfo& a : m_lib.actors)
		{
			if (a.aliases.IsEmpty()) continue;
			const CString all = a.name + L"," + a.aliases;
			CString key = a.name;
			key.MakeLower();
			aliasMap[key] = all;
			for (const CString& s : CVideoLibrary::SplitList(a.aliases))
			{
				CString sk = s;
				sk.MakeLower();
				aliasMap.emplace(sk, all);
			}
		}
	}
	// 배우의 출연작 보기: 영상의 표기가 그 배우의 이름이거나 별칭이면 포함
	const std::map<CString, int> actorIndex = (m_mode == MODE_ACTOR) ? m_lib.ActorNameIndex() : std::map<CString, int>();
	CString actorTarget = m_catValue;
	actorTarget.MakeLower();

	m_list.SetItemState(-1, 0, LVIS_SELECTED | LVIS_FOCUSED);
	// 카드의 순번 (1/3): 같은 폴더 · 같은 묶음 이름(마지막 '_' 왼쪽)의 파일 수
	m_partTotal.clear();
	for (const VideoItem& pv : m_lib.items)
	{
		CString key;
		int num = 0;
		SplitPartName(pv.path, key, num);
		++m_partTotal[key];
	}
	m_view.clear();
	for (size_t i = 0; i < m_lib.items.size(); ++i)
	{
		const VideoItem& v = m_lib.items[i];
		if (v.rating < minRating)
			continue;
		if (m_mode != MODE_VIDEO && m_catKind != CAT_ALL)
		{
			const std::vector<CString> vals = GetCategoryValues(v, m_mode);
			if (m_catKind == CAT_LABEL)
			{
				if (v.label.IsEmpty() || v.label.CompareNoCase(m_catValue) != 0) continue;   // 레이블의 영상
			}
			else if (m_catKind == CAT_NONE)
			{
				if (!vals.empty()) continue;
			}
			else
			{
				bool hit = false;
				CString lb = v.label;
				lb.Trim();
				if (m_mode == MODE_STUDIO && !lb.IsEmpty())
				{
					// 제작사 카드의 영상 목록: 레이블 영상은 그 레이블의 상위 제작사가 이 제작사일 때 (하위 레이블 포함 - 카드 합계와 같게)
					const int li = m_lib.FindLabel(lb);
					CString parent = (li >= 0) ? m_lib.labelInfos[li].parent : CString();
					parent.Trim();
					if (parent.IsEmpty())
						parent = v.studio;   // 등록되지 않았거나 상위가 없는 레이블 → 영상에 지정한 제작사
					parent.Trim();
					hit = parent.CompareNoCase(m_catValue) == 0;
				}
				else
				{
					for (const CString& n : vals)
					{
						if (n.CompareNoCase(m_catValue) == 0 ||
							(m_mode == MODE_ACTOR && m_lib.ActorKeyOf(actorIndex, n) == actorTarget)) { hit = true; break; }
					}
				}
				if (!hit) continue;
			}
		}
		if (!terms.empty())
		{
			CString hay = v.FileName() + L"\n" + v.code + L"\n" + v.title + L"\n" + v.release + L"\n" + v.actors + L"\n" + v.actorAliases + L"\n" + v.studio + L"\n" + v.label + L"\n" + v.series + L"\n" + v.seriesTitle + L"\n" + v.tags;   // 영상 메모 기능 삭제
			if (!v.studio.IsEmpty())
			{
				const int sn = m_lib.FindNamed(LIST_STUDIO, v.studio);   // 스튜디오 서브이름으로도 검색
				if (sn >= 0 && !m_lib.studios[sn].subName.IsEmpty())
					hay += L"\n" + m_lib.studios[sn].subName;
			}
			if (!aliasMap.empty() && !v.actors.IsEmpty())
			{
				for (const CString& n : CVideoLibrary::SplitList(v.actors))
				{
					CString key = n;
					key.MakeLower();
					auto it = aliasMap.find(key);
					if (it != aliasMap.end())
						hay += L"\n" + it->second;
				}
			}
			hay.MakeLower();
			bool ok = true;
			for (const CString& t : terms)
			{
				if (hay.Find(t) < 0) { ok = false; break; }
			}
			if (!ok) continue;
		}
		m_view.push_back(static_cast<int>(i));
	}
	// 영상 탭 장르 칩: 지금까지 걸러진 영상 기준으로 태그별 건수 → 고른 태그가 있으면 그 태그 영상만
	if (GenreBarActive())
	{
		SyncGenreKey();
		const CString& genreSel = m_genreSel[GenreSlot()];
		const std::vector<int> before = m_view;
		UpdateGenreBar(before);
		if (!genreSel.IsEmpty())
		{
			m_view.clear();
			for (int i : before)
			{
				for (const CString& t : CVideoLibrary::SplitList(m_lib.items[i].tags))
				{
					CString tt = t;
					tt.Trim();
					if (tt.CompareNoCase(genreSel) == 0) { m_view.push_back(i); break; }
				}
			}
		}
	}

	SortView();
	if (VideoLabelActive())
		GroupViewByLabel();   // [레이블]: 품번 DB 의 레이블 순번으로 고정 (정렬 콤보 무시)
	// 분할 영상 합쳐서 보기: 같은 묶음 파트를 첫 파트 자리에 번호 순으로 붙임 (페이지 · 격자는 카드 단위)
	const bool merge = m_mergeParts && !YearViewActive();
	BuildMergedView(merge);
	// 페이지 나누기: 정렬된 전체 중 지금 페이지만 표시 (m_view = 그 페이지의 항목)
	m_totalVideoBytes = 0;
	for (int i : m_view)
		m_totalVideoBytes += m_lib.items[i].size;
	m_totalVideo = merge ? static_cast<int>(m_gridRows.size()) : static_cast<int>(m_view.size());   // 합쳐 보기: 카드 수
	{
		int first = 0, last = m_totalVideo;
		// 배우 격자 등에서 불려도 영상 페이지 (영상 탭 목록은 영상 탭의 페이지당 개수, 출연작/영상 화면은 지금 탭 값)
		if (m_drill.IsEmpty())
			SlicePage(m_pageVideoMain, m_totalVideo, first, last, m_pageSizes[MODE_VIDEO]);
		else if (!YearViewActive())   // 연도별 보기는 페이지를 나누지 않고 전부
			SlicePage(m_pageDrill, m_totalVideo, first, last);
		if (first > 0 || last < m_totalVideo)
		{
			if (merge)
			{
				// 카드 범위 → 행 범위 (묶음은 붙어 있으므로 카드 경계에서 자름)
				const int rowFirst = m_gridRows[first];
				const int rowLast = (last < static_cast<int>(m_gridRows.size())) ? m_gridRows[last] : static_cast<int>(m_view.size());
				m_view = std::vector<int>(m_view.begin() + rowFirst, m_view.begin() + rowLast);
				BuildMergedView(true);   // 이 페이지의 칸 표 (순서는 이미 묶음끼리 붙어 있어 그대로)
			}
			else
				m_view = std::vector<int>(m_view.begin() + first, m_view.begin() + last);
		}
	}
	m_list.SetItemCountEx(static_cast<int>(m_view.size()), LVSICF_NOSCROLL);
	m_list.Invalidate(FALSE);
	AutoSizeListColumns();   // 세로 스크롤바가 생기거나 없어지면 폭이 바뀜
	UpdateLabelLines();      // [레이블]: 줄 배치 + 묶음 머리줄 (아니면 지움)
	m_grid.Refresh();

	if (!keepPath.IsEmpty())
		SelectPath(keepPath);

	// 선택하던 동영상이 목록에서 빠졌으면 상세 표시도 비움
	if (GetSelectedItem() < 0 && m_curItem >= 0)
	{
		CommitDetails();
		ShowDetails(-1);
	}

	UpdateStatus();
	UpdatePager();
	if (GenreBarActive())
		RelayoutToolbarHeader();   // 장르 칩 줄 높이 · 페이지 버튼이 정해진 뒤 머리 영역 다시 (겹침 방지)
	if (YearViewActive())
		RebuildYearView();
}

void CRuliTissueDlg::SortView()
{
	const auto& items = m_lib.items;
	const int col = m_sortColumn;
	const bool asc = m_sortAsc;
	// 배우수 정렬: 영상마다 참여 배우 수를 미리 셈 (비교할 때마다 나누지 않게)
	std::vector<int> actorCount;
	if (col == SORT_ACTORCOUNT)
	{
		actorCount.assign(items.size(), 0);
		for (int i : m_view)
			if (i >= 0 && i < static_cast<int>(items.size()))
				actorCount[i] = static_cast<int>(CVideoLibrary::SplitList(items[i].actors).size());
	}
	// 재생 시간 · 해상도 정렬: 읽어 둔 미디어 정보(카드 · 리스트에 표시한 것)만 - 모르면 0
	std::vector<ULONGLONG> mediaKey;
	if (col == SORT_DURATION || col == SORT_RES)
	{
		mediaKey.assign(items.size(), 0);
		for (int i : m_view)
		{
			if (i < 0 || i >= static_cast<int>(items.size()))
				continue;
			CString key = items[i].path;
			key.MakeLower();
			auto mit = m_cardMedia.find(key);
			if (mit != m_cardMedia.end() && mit->second.ok)
				mediaKey[i] = (col == SORT_DURATION) ? mit->second.duration100ns : static_cast<ULONGLONG>(mit->second.width) * mit->second.height;
		}
	}

	std::stable_sort(m_view.begin(), m_view.end(), [&](int a, int b)
	{
		const VideoItem& x = items[a];
		const VideoItem& y = items[b];
		// 저장된 항목을 먼저, 임시 항목(정보 저장 전)은 뒤에 (정렬 방향과 상관없이)
		if (x.pending != y.pending)
			return !x.pending;
		int c = 0;
		switch (col)
		{
		case COL_SIZE:   c = (x.size < y.size) ? -1 : (x.size > y.size ? 1 : 0); break;
		case COL_DATE:   c = (x.modified < y.modified) ? -1 : (x.modified > y.modified ? 1 : 0); break;
		case COL_RATING: c = x.rating - y.rating; break;
		case COL_TITLE:  c = ::StrCmpLogicalW(x.title, y.title); break;
		case COL_RELEASE: c = x.release.Compare(y.release); break;   // YYYY-MM-DD 이므로 문자열 비교 = 날짜 비교
		case COL_ACTORS: c = ::StrCmpLogicalW(x.actors, y.actors); break;
		case COL_STUDIO: c = ::StrCmpLogicalW(x.studio, y.studio); break;
		case COL_TAGS:   c = ::StrCmpLogicalW(x.tags, y.tags); break;
		case COL_PATH:   c = ::StrCmpLogicalW(x.path, y.path); break;
		default:
			if (col == SORT_ACTORCOUNT)
				c = actorCount[a] - actorCount[b];   // 참여 배우 수
			else if (col == SORT_CODE)
				c = ::StrCmpLogicalW(x.code, y.code);
			else if (col == SORT_LABEL)
				c = ::StrCmpLogicalW(x.label, y.label);
			else if (col == SORT_DURATION || col == SORT_RES)
				c = (mediaKey[a] < mediaKey[b]) ? -1 : (mediaKey[a] > mediaKey[b] ? 1 : 0);
			else if (col == SORT_PLAYCOUNT)
				c = x.playCount - y.playCount;
			else if (col == SORT_LASTPLAYED)
				c = x.lastPlayed.Compare(y.lastPlayed);   // "YYYY-MM-DD HH:MM" → 문자열 비교 = 시간 비교 (안 본 영상은 빈칸 = 가장 오래됨)
			break;
		}
		if (c == 0)
			c = ::StrCmpLogicalW(::PathFindFileNameW(x.path), ::PathFindFileNameW(y.path));
		return asc ? (c < 0) : (c > 0);
	});
}

void CRuliTissueDlg::UpdateSortArrows()
{
	CHeaderCtrl* header = m_list.GetHeaderCtrl();
	if (!header) return;
	const int n = header->GetItemCount();
	for (int i = 0; i < n; ++i)
	{
		HDITEM hd = {};
		hd.mask = HDI_FORMAT;
		header->GetItem(i, &hd);
		hd.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
		if (i < LC_COUNT && kListSort[i] == m_sortColumn)   // [리스트] 열 → 정렬 기준
			hd.fmt |= m_sortAsc ? HDF_SORTUP : HDF_SORTDOWN;
		header->SetItem(i, &hd);
	}
}

void CRuliTissueDlg::SelectPath(const CString& path)
{
	if (path.IsEmpty()) return;
	for (size_t row = 0; row < m_view.size(); ++row)
	{
		if (m_lib.items[m_view[row]].path.CompareNoCase(path) == 0)
		{
			const int r = static_cast<int>(row);
			m_list.SetItemState(r, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
			m_list.EnsureVisible(r, FALSE);
			return;
		}
	}
}

void CRuliTissueDlg::UpdateStatus()
{
	if (IsActorGridMode())
	{
		CString a;
		a.Format(L"배우 %d명 (표시 %d명) · 더블클릭하면 출연작 보기",
			static_cast<int>(m_lib.actors.size()), static_cast<int>(m_actorRows.size()));
		m_staticStatus.SetWindowText(a);
		return;
	}
	if (IsCategoryListMode())
	{
		CString c;
		c.Format(L"%s %d개 · 더블클릭하면 영상 보기",
			m_mode == MODE_STUDIO ? L"제작사" : (m_mode == MODE_COLLECTION ? L"컬렉션" : L"태그"),
			static_cast<int>(m_mode == MODE_COLLECTION ? m_lib.collectionInfos.size() : m_lib.NamedList(NamedKind()).size()));
		m_staticStatus.SetWindowText(c);
		return;
	}
	CString s;
	// 분할 영상 합쳐 보기: 묶음 = 1개
	std::set<CString> seenWork;
	int dbCount = 0, pendingCount = 0;
	for (size_t i = 0; i < m_lib.items.size(); ++i)
	{
		const bool pend = m_lib.items[i].pending;
		if (CountOnce(seenWork, static_cast<int>(i), pend ? L"P" : L"D"))
			++(pend ? pendingCount : dbCount);
	}
	s.Format(L"DB %d개 · 임시 %d개 · 표시 %d개 · 등록 폴더 %d개",
		dbCount, pendingCount,
		CountWorks(m_view),
		static_cast<int>(m_lib.folders.size()));
	m_staticStatus.SetWindowText(s);
}

// ---------------------------------------------------------------------------
// 페이지 나누기 (각 탭 목록 위 도구줄)

void CRuliTissueDlg::ApplyTabPageSize()
{
	if (m_mode < MODE_VIDEO || m_mode >= MODE_COUNT)
		return;
	m_pageSize = m_drillFilters ? m_drillPageSizes[m_drillCtx] : m_pageSizes[m_mode];   // 출연작 / 제작사 영상 화면은 따로
	for (int i = 0; i < m_comboPageSize.GetCount(); ++i)
	{
		if (static_cast<int>(m_comboPageSize.GetItemData(i)) == m_pageSize)
		{
			m_comboPageSize.SetCurSel(i);
			break;
		}
	}
}

int& CRuliTissueDlg::CurPageRef()
{
	if (IsActorGridMode())
		return m_pageActor;
	if (IsCategoryListMode())
		return m_pageCat;
	return m_drill.IsEmpty() ? m_pageVideoMain : m_pageDrill;
}

int CRuliTissueDlg::CurTotal() const
{
	if (IsActorGridMode())
		return m_totalActor;
	if (IsCategoryListMode())
		return m_totalCat;
	return m_totalVideo;
}

void CRuliTissueDlg::SlicePage(int& page, int total, int& first, int& last, int size) const
{
	if (size < 0)
		size = EffPageSize();
	const int pages = PageCount(total, size);
	page = (std::max)(0, (std::min)(page, pages - 1));   // 개수가 줄었으면 마지막 페이지로
	if (size <= 0)
	{
		first = 0;
		last = total;
		return;
	}
	first = (std::min)(total, page * size);
	last = (std::min)(total, first + size);
}

void CRuliTissueDlg::UpdatePager()
{
	if (!GetDlgItem(IDC_PAGE_FIRST))
		return;
	const int total = CurTotal();
	const int pages = PageCount(total);
	int& pageRef = CurPageRef();
	pageRef = (std::max)(0, (std::min)(pageRef, pages - 1));
	const int page = pageRef;

	// 번호 버튼: 지금 페이지를 가운데로 최대 5개
	const bool treemap = ActorTreemapActive() || VideoLabelActive() || StudioTreeActive();   // 배우 [트리맵] · 영상 [레이블] · 제작사 [계층]: 페이지 없이 전체 → 페이지 버튼 숨김
	const int nShow = treemap ? 0 : (std::min)(5, pages);
	const int start = (std::max)(0, (std::min)(page - 2, pages - nShow));
	bool relayout = false;
	auto show = [&](UINT id, bool on)
	{
		CWnd* w = GetDlgItem(id);
		const bool was = (w->GetStyle() & WS_VISIBLE) != 0;
		if (was != on)
		{
			w->ShowWindow(on ? SW_SHOW : SW_HIDE);
			relayout = true;
		}
	};
	for (int i = 0; i < 5; ++i)
	{
		const UINT id = IDC_PAGE_N1 + i;
		const bool on = i < nShow;
		show(id, on);
		if (on)
		{
			CString t;
			t.Format(L"%d", start + i + 1);
			CString cur;
			GetDlgItemText(id, cur);
			if (cur != t)
				SetDlgItemText(id, t);
			m_pageButtons[2 + i].SetChecked(start + i == page);   // 지금 페이지 = 파란색
		}
	}
	const bool many = !treemap && pages > 1;
	show(IDC_PAGE_FIRST, many);
	show(IDC_PAGE_PREV, many);
	show(IDC_PAGE_NEXT, many);
	show(IDC_PAGE_LAST, many);
	GetDlgItem(IDC_PAGE_FIRST)->EnableWindow(page > 0);
	GetDlgItem(IDC_PAGE_PREV)->EnableWindow(page > 0);
	GetDlgItem(IDC_PAGE_NEXT)->EnableWindow(page < pages - 1);
	GetDlgItem(IDC_PAGE_LAST)->EnableWindow(page < pages - 1);
	for (int i : { 0, 1, 7, 8 })
		m_pageButtons[i].SetChecked(false);

	// 개수 요약: 1-250 / 1,251개 (영상은 전체 크기)
	auto withComma = [](int n) -> CString
	{
		CString s;
		s.Format(L"%d", n);
		for (int i = s.GetLength() - 3; i > 0; i -= 3)
			s.Insert(i, L',');
		return s;
	};
	int first = 0, last = 0;
	int p = page;
	SlicePage(p, total, first, last);
	CString info;
	if (total <= 0)
		info = L"0개";
	else if (treemap)
		info.Format(L"배우 %s명", static_cast<LPCWSTR>(withComma(total)));
	else
		info.Format(L"%s-%s / %s개", static_cast<LPCWSTR>(withComma(first + 1)), static_cast<LPCWSTR>(withComma(last)), static_cast<LPCWSTR>(withComma(total)));
	if (!IsActorGridMode() && !IsCategoryListMode() && total > 0)
		info += L"  (" + FormatSize(m_totalVideoBytes) + L")";
	CString cur;
	GetDlgItemText(IDC_STATIC_PAGEINFO, cur);
	if (cur != info)
		SetDlgItemText(IDC_STATIC_PAGEINFO, info);
	show(IDC_STATIC_PAGEINFO, !VideoLabelActive());   // [레이블]: 개수 · 용량 줄 숨김

	if (relayout && m_layoutReady)
	{
		CRect client;
		GetClientRect(&client);
		LayoutControls(client.Width(), client.Height());
	}
}

void CRuliTissueDlg::OnPageButton(UINT nID)
{
	const int total = CurTotal();
	const int pages = PageCount(total);
	int& page = CurPageRef();
	int want = page;
	switch (nID)
	{
	case IDC_PAGE_FIRST: want = 0; break;
	case IDC_PAGE_PREV:  want = page - 1; break;
	case IDC_PAGE_NEXT:  want = page + 1; break;
	case IDC_PAGE_LAST:  want = pages - 1; break;
	default:
	{
		CString t;
		GetDlgItemText(nID, t);
		want = _wtoi(t) - 1;
		break;
	}
	}
	want = (std::max)(0, (std::min)(want, pages - 1));
	if (want == page)
		return;
	page = want;
	CommitDetails();
	if (IsActorGridMode())
	{
		RebuildActorGrid();
		if (!m_actorRows.empty()) m_actorGrid.EnsureVisible(0);
	}
	else if (IsCategoryListMode())
	{
		RebuildCategories();
		if (!m_catRows.empty()) { m_catGrid.EnsureVisible(0); m_listCat.EnsureVisible(0, FALSE); }
	}
	else
	{
		ApplyFilter();
		if (!m_view.empty()) { m_grid.EnsureVisible(0); m_list.EnsureVisible(0, FALSE); }
	}
}

void CRuliTissueDlg::OnCbnSelchangePageSize()
{
	const int sel = m_comboPageSize.GetCurSel();
	if (sel < 0)
		return;
	const int size = static_cast<int>(m_comboPageSize.GetItemData(sel));
	if (size == m_pageSize)
		return;
	// 지금 탭의 목록만: 보던 첫 항목이 들어 있는 페이지로
	auto keep = [&](int& page)
	{
		const int firstIdx = (m_pageSize > 0) ? page * m_pageSize : 0;
		page = (size > 0) ? firstIdx / size : 0;
	};
	if (m_drillFilters)
	{
		// 배우 출연작 화면: 그 화면 값만 따로 저장
		keep(m_pageDrill);
		m_pageSize = size;
		m_drillPageSizes[m_drillCtx] = size;
		AfxGetApp()->WriteProfileInt(L"Settings", DrillKey(L"PageSize"), size);
		CommitDetails();
		ApplyFilter();
		return;
	}
	if (m_mode == MODE_VIDEO)
		keep(m_pageVideoMain);
	keep(m_pageDrill);
	if (m_mode == MODE_ACTOR)
		keep(m_pageActor);
	if (m_mode == MODE_STUDIO || m_mode == MODE_TAG || m_mode == MODE_COLLECTION)
		keep(m_pageCat);
	m_pageSize = size;
	m_pageSizes[m_mode] = size;   // 이 탭에만 저장
	CString key;
	key.Format(L"PageSize%d", m_mode);
	AfxGetApp()->WriteProfileInt(L"Settings", key, m_pageSize);
	CommitDetails();
	ApplyFilter();
	if (IsActorGridMode())
		RebuildActorGrid();
	else if (IsCategoryListMode())
		RebuildCategories();
}

void CRuliTissueDlg::OnEnChangeSearch()
{
	m_searchClear.UpdateVisible();   // 글자가 있을 때만 ✕
	ResetCurPage();   // 검색어가 바뀌면 첫 페이지부터
	ApplyFilter();
	if (IsActorGridMode())
		RebuildActorGrid();   // 배우 격자에서는 이름/별칭 검색
	else if (IsCategoryListMode())
		RebuildCategories();  // 스튜디오/태그 목록에서는 이름 검색
}

void CRuliTissueDlg::OnCbnSelchangeFilter()
{
	if (m_drillFilters)
		AfxGetApp()->WriteProfileInt(L"Settings", DrillKey(L"Rating"), (std::max)(0, m_comboFilter.GetCurSel()));   // 출연작 / 제작사 영상 화면 별점 (따로 저장)
	ResetCurPage();
	ApplyFilter();
}

void CRuliTissueDlg::SetSortDirButton(bool asc)
{
	// 정렬 방향 버튼: 글자 대신 아이콘 (위 화살표 + 짧은→긴 막대 / 아래 화살표 + 긴→짧은 막대), 이름은 툴팁
	const wchar_t* name = asc ? L"오름차순" : L"내림차순";
	SetDlgItemText(IDC_BTN_SORTDIR, name);
	for (CDarkButton& b : m_darkButtons)
		if (b.GetSafeHwnd() && b.GetDlgCtrlID() == IDC_BTN_SORTDIR)
		{
			b.SetIcon(asc ? CDarkButton::ICON_SORT_ASC : CDarkButton::ICON_SORT_DESC);
			b.SetTooltip(name);
		}
}

void CRuliTissueDlg::UpdateSortUI()
{
	// 정렬 콤보: 배우 격자는 [이름 | 작품수], 제작사 · 태그 카드는 [이름 | 영상수], 그 외(영상)는 영상 정렬 기준
	const int kind = IsActorGridMode() ? 1 : (IsCatCardMode() ? 2 : 0);
	if (kind != m_sortComboKind)
	{
		m_sortComboKind = kind;
		m_comboSort.ResetContent();
		if (kind == 1)
		{
			m_comboSort.AddString(L"이름");
			m_comboSort.AddString(L"작품수");
		}
		else if (kind == 2)
		{
			m_comboSort.AddString(L"이름");
			m_comboSort.AddString(L"영상수");
		}
		else
		{
			const wchar_t* const sortNames[] = { L"이름", L"제목", L"크기", L"수정일", L"별점",
			                                     L"발매일", L"배우", L"제작사", L"태그", L"경로", L"배우수", L"품번", L"레이블", L"재생 시간", L"해상도", L"재생 횟수", L"최근 재생" };   // 배우수 = 참여 배우 수 (SORT_ACTORCOUNT)
			for (const wchar_t* n : sortNames)
				m_comboSort.AddString(n);
		}
	}
	if (kind == 1)
	{
		m_comboSort.SetCurSel(m_actorSortCol);
		SetSortDirButton(m_actorSortAsc);
		AfxGetApp()->WriteProfileInt(L"Settings", L"ActorSortColumn", m_actorSortCol);
		AfxGetApp()->WriteProfileInt(L"Settings", L"ActorSortAsc", m_actorSortAsc ? 1 : 0);
		return;
	}
	if (kind == 2)
	{
		// 제작사 / 태그 / 컬렉션 탭은 따로 기억
		m_comboSort.SetCurSel(CatSortCol());
		SetSortDirButton(CatSortAsc());
		AfxGetApp()->WriteProfileInt(L"Settings", CString(CatSortKey()) + L"Column", CatSortCol());
		AfxGetApp()->WriteProfileInt(L"Settings", CString(CatSortKey()) + L"Asc", CatSortAsc() ? 1 : 0);
		return;
	}
	m_comboSort.SetCurSel(m_sortColumn);
	SetSortDirButton(m_sortAsc);
	// 배우 출연작 화면은 따로 저장
	AfxGetApp()->WriteProfileInt(L"Settings", m_drillFilters ? DrillKey(L"SortColumn") : CString(L"SortColumn"), m_sortColumn);
	AfxGetApp()->WriteProfileInt(L"Settings", m_drillFilters ? DrillKey(L"SortAsc") : CString(L"SortAsc"), m_sortAsc ? 1 : 0);
	UpdateSortArrows();   // [리스트] 열 머리글의 정렬 삼각형도
}

void CRuliTissueDlg::OnCbnSelchangeSort()
{
	const int sel = m_comboSort.GetCurSel();
	if (IsActorGridMode())
	{
		// 배우 격자: 이름 = 가나다순부터, 작품수 = 많은 순부터
		if (sel < 0 || sel > 1 || sel == m_actorSortCol)
			return;
		m_actorSortCol = sel;
		m_actorSortAsc = (sel == 0);
		m_pageActor = 0;
		UpdateSortUI();
		RebuildActorGrid();
		return;
	}
	if (IsCatCardMode())
	{
		// 제작사 · 태그 카드: 이름 = 가나다순부터, 영상수 = 많은 순부터
		if (sel < 0 || sel > 1 || sel == CatSortCol())
			return;
		CatSortCol() = sel;
		CatSortAsc() = (sel == 0);
		m_pageCat = 0;
		UpdateSortUI();
		RebuildCategories();
		if (m_mode == MODE_TAG)
			m_catGrid.ScrollToTop();   // 태그 탭: 정렬(이름 / 영상수)을 바꾸면 스크롤은 맨 위부터
		return;
	}
	if (sel < 0 || sel == m_sortColumn)
		return;
	m_sortColumn = sel;
	// 날짜/크기/별점은 큰 값(최신)부터, 나머지는 가나다순부터
	m_sortAsc = !SortDescFirst(m_sortColumn);   // 배우수 · 재생 시간 · 해상도도 큰 값부터
	ResetCurPage();
	UpdateSortArrows();
	UpdateSortUI();
	ApplyFilter();
}

void CRuliTissueDlg::OnBnClickedSortDir()
{
	if (IsActorGridMode())
	{
		m_actorSortAsc = !m_actorSortAsc;
		m_pageActor = 0;
		UpdateSortUI();
		RebuildActorGrid();
		return;
	}
	if (IsCatCardMode())
	{
		CatSortAsc() = !CatSortAsc();
		m_pageCat = 0;
		UpdateSortUI();
		RebuildCategories();
		return;
	}
	ResetCurPage();
	m_sortAsc = !m_sortAsc;
	UpdateSortArrows();
	UpdateSortUI();
	ApplyFilter();
}

// ---------------------------------------------------------------------------
// 보기 전환 (영상 / 배우 / 스튜디오 / 태그)

const CMediaInfoLabel::Info* CRuliTissueDlg::CardMediaInfo(const CString& path)
{
	if (path.IsEmpty())
		return nullptr;
	CString key = path;
	key.MakeLower();
	bool online = true;
	if (m_lib.IsRemovableItem(path, &online) && !online)
		return nullptr;   // 연결 안 된 이동식 디스크: 카드에 해상도 · 재생 시간 표시 안 함, 읽지도 않음 (실패를 기억하지 않게 → 연결되면 그때 읽음)
	auto it = m_cardMedia.find(key);
	if (it != m_cardMedia.end())
		return &it->second;
	if (!m_cardMediaRequested.insert(key).second)
		return nullptr;   // 읽는 중
	if (!m_mediaQ)
	{
		// 처음 요청할 때 읽기 스레드 하나 시작 (대기열이 비면 기다림, 프로그램이 끝날 때까지)
		m_mediaQ = std::make_shared<MediaQueue>();
		m_mediaQ->hwnd = GetSafeHwnd();
		std::shared_ptr<MediaQueue> q = m_mediaQ;
		m_mediaThread = std::thread([q]()
		{
			const HRESULT hr = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
			// 낮은 우선순위 (CPU · 디스크 I/O 모두) - 화면 그리기 · 조작을 방해하지 않게
			::SetThreadPriority(::GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
			for (;;)
			{
				CString p;
				{
					std::unique_lock<std::mutex> lock(q->mx);
					q->cv.wait(lock, [&q]() { return q->stop || !q->q.empty(); });
					if (q->stop)
						break;
					p = q->q.front();
					q->q.pop_front();
				}
				if (!::IsWindow(q->hwnd))
					break;
				CardMediaResult* r = new CardMediaResult;
				r->key = p;
				r->key.MakeLower();
				r->info = CMediaInfoLabel::ReadInfoCached(p);   // 디스크 캐시(mediainfo.vmdb) → 없거나 파일이 바뀌었으면 읽음
				if (!::PostMessageW(q->hwnd, WM_APP_CARD_MEDIA, 0, reinterpret_cast<LPARAM>(r)))
				{
					delete r;
					break;
				}
			}
			if (SUCCEEDED(hr))
				::CoUninitialize();
		});
	}
	{
		std::lock_guard<std::mutex> lock(m_mediaQ->mx);
		m_mediaQ->q.push_back(path);
	}
	m_mediaQ->cv.notify_one();
	return nullptr;
}

void CRuliTissueDlg::StopCardMediaThread()
{
	// 읽기 스레드 끝내기: 대기열을 비우고 멈춤 신호 → 지금 읽는 파일이 끝날 때까지 기다림
	if (m_mediaQ)
	{
		{
			std::lock_guard<std::mutex> lock(m_mediaQ->mx);
			m_mediaQ->stop = true;
			m_mediaQ->q.clear();
		}
		m_mediaQ->cv.notify_all();
	}
	if (m_mediaThread.joinable())
		m_mediaThread.join();
	m_mediaQ.reset();
	m_cardMediaRequested.clear();   // 읽지 못한 요청은 다시 요청할 수 있게 (이미 받은 정보는 m_cardMedia 에 남음)
	// 아직 처리하지 못한 결과 메시지의 메모리 정리
	MSG msg;
	while (::PeekMessageW(&msg, GetSafeHwnd(), WM_APP_CARD_MEDIA, WM_APP_CARD_MEDIA, PM_REMOVE))
		delete reinterpret_cast<CardMediaResult*>(msg.lParam);
}

void CRuliTissueDlg::ForgetFailedMediaInfo()
{
	// 읽지 못한(ok = false) 결과만 지움 → 다음에 그릴 때 다시 읽기 요청 (읽은 정보는 그대로)
	for (auto it = m_cardMedia.begin(); it != m_cardMedia.end();)
	{
		if (!it->second.ok)
		{
			m_cardMediaRequested.erase(it->first);
			it = m_cardMedia.erase(it);
		}
		else
			++it;
	}
	if (m_mediaInfo.GetSafeHwnd())
		m_mediaInfo.ForgetFailed();   // 상세의 해상도 · 재생 시간 칸도
}

void CRuliTissueDlg::OnDestroy()
{
	FlushDeferredSave();   // 미뤄 둔 별점 저장
	// 내장 플레이어: 보던 위치 저장 후 mpv 정리
	if (m_playerOn)
	{
		SaveResume(m_playerItem, m_player.Position(), m_player.Duration());
		m_player.Close();
		m_playerOn = false;
	}
	// 영상 검사 창: 검사 중이면 ffmpeg 를 끝내고 기다린 뒤 닫음
	if (m_pCheckDlg)
	{
		if (m_pCheckDlg->GetSafeHwnd())
			m_pCheckDlg->DestroyWindow();
		delete m_pCheckDlg;
		m_pCheckDlg = nullptr;
	}
	// 스크린샷 추출 중이면 대기열은 버리고 멈춤 신호 → 지금 장면이 끝날 때까지 기다림, 남은 결과 메시지 정리
	m_shotQueue.clear();
	m_shotCancel = true;
	if (m_shotThread.joinable())
		m_shotThread.join();
	// 미리보기 영상: 재생 멈춤, 만드는 중이면 ffmpeg 를 끝내고 기다림, 남은 결과 메시지 정리
	KillTimer(kPreviewHoverTimer);
	KillTimer(kGearSpinTimer);
	KillTimer(kLoadAnimTimer);
	m_loadAnimOn = false;
	StopPreviewPlayer();
	StopWallPlayers();
	m_wallRenderer.Destroy();   // 렌더 스레드 · 디코더 정리 (격자 창이 없어지기 전에)
	if (m_wallOverlay.GetSafeHwnd())
		m_wallOverlay.DestroyWindow();
	if (m_gridPartOverlay.GetSafeHwnd())
		m_gridPartOverlay.DestroyWindow();
	if (m_pkgPartOverlay.GetSafeHwnd())
		m_pkgPartOverlay.DestroyWindow();
	m_prevQueue.clear();
	m_prevCancel = true;
	if (m_prevThread.joinable())
		m_prevThread.join();
	{
		MSG msg;
		while (::PeekMessageW(&msg, GetSafeHwnd(), WM_APP_PREVIEW_DONE, WM_APP_PREVIEW_DONE, PM_REMOVE))
			delete reinterpret_cast<PreviewVideo::Result*>(msg.lParam);
	}
	{
		MSG msg;
		while (::PeekMessageW(&msg, GetSafeHwnd(), WM_APP_SHOT_DONE, WM_APP_SHOT_DONE, PM_REMOVE))
			delete reinterpret_cast<ShotResult*>(msg.lParam);
	}
	StopCardMediaThread();
	{
		// 해상도 · 재생 시간 디스크 캐시 저장 (DB 에 있는 영상만 남김)
		std::set<CString> keep;
		for (const VideoItem& v : m_lib.items)
		{
			CString k = v.path;
			k.MakeLower();
			keep.insert(k);
		}
		CMediaInfoLabel::SaveDiskCache(&keep);
	}
	StopCoverThreads();
	if (m_fadeTimer)
	{
		KillTimer(kOverlayFadeTimer);
		m_fadeTimer = 0;
	}
	CDialogEx::OnDestroy();
}

LRESULT CRuliTissueDlg::OnCardMediaReady(WPARAM, LPARAM lParam)
{
	std::unique_ptr<CardMediaResult> r(reinterpret_cast<CardMediaResult*>(lParam));
	if (!r)
		return 0;
	m_cardMedia[r->key] = r->info;
	if (m_mediaInfo.GetSafeHwnd() && m_mediaInfo.IsPath(r->key))
	{
		// 영상 상세의 fps / 해상도 (ShowDetails 가 백그라운드 읽기를 요청한 것) - 폭이 바뀌면 파일 이름 칸도 다시 맞춤
		const int before = m_mediaInfo.NeededWidth();
		m_mediaInfo.SetInfo(r->key, r->info);
		if (m_layoutReady && m_mediaInfo.NeededWidth() != before)
		{
			CRect client;
			GetClientRect(&client);
			LayoutControls(client.Width(), client.Height());
		}
	}
	if (r->info.ok && m_grid.GetSafeHwnd() && m_grid.IsWindowVisible())
		m_grid.Invalidate(FALSE);   // 받은 해상도 · 재생 시간으로 다시 그림
	if (r->info.ok && m_homeOn && m_homeHero >= 0 && m_homeHero < static_cast<int>(m_lib.items.size()) && m_homeView.GetSafeHwnd())
	{
		CString hk = m_lib.items[m_homeHero].path;
		hk.MakeLower();
		if (hk == r->key)
			m_homeView.HeroInfoChanged();   // 홈 배너 해상도 마크
	}
	if (r->info.ok && VideoListActive() && m_list.GetSafeHwnd() && !m_listMediaTimer)
	{
		// [리스트] 재생 시간 · 해상도 열: 결과가 연달아 오므로 0.15초 모아서 한 번만 다시 그림 (결과마다 표 전체를 다시 그리면 스크롤이 느려짐)
		m_listMediaTimer = SetTimer(kListMediaTimer, 150, nullptr) != 0;
	}
	return 0;
}

void CRuliTissueDlg::OnModeChanged(UINT nID)
{
	const int mode = static_cast<int>(nID) - IDC_RADIO_VIDEO;
	if (m_playerOn)
		ExitPlayer();   // 탭을 누르면 재생 중인 내장 플레이어는 끔 (같은 탭이면 목록으로 돌아오기만)
	if (m_homeOn)
		ShowHome(false);   // 홈에서 탭 버튼: 홈을 닫고 그 탭 (홈 전에 보던 탭이면 그 화면 그대로)
	if (mode == m_mode || mode < MODE_VIDEO || mode >= MODE_COUNT)
		return;

	CommitDetails();
	LeaveActorDrillFilters();   // 배우 출연작 화면에서 탭을 바꾸면 영상 탭 값으로 되돌림
	m_mode = mode;
	m_catKind = CAT_ALL;
	m_catValue.Empty();
	m_drill.Empty();
	m_drillActorIdx = -1;
	m_pageActor = 0;   // 탭을 바꾸면 배우 · 제작사/태그 목록은 첫 페이지부터 (영상 탭은 보던 페이지 유지)
	m_pageCat = 0;
	m_pageDrill = 0;
	// 탭을 바꾸면 모든 화면의 고른 장르 칩을 풂 ([장르숨김|전체] 선택은 그대로)
	if (!m_genreSel[0].IsEmpty())
		m_pageVideoMain = 0;   // 영상 탭은 거르던 목록의 페이지였으므로 첫 페이지부터
	for (CString& s : m_genreSel)
		s.Empty();
	// 탭을 바꾸면 카드 체크도 모두 풂 (배우 · 제작사 · 태그 · 컬렉션 · 영상)
	m_actorChecked.clear();
	for (std::set<CString>& s : m_catChecked)
		s.clear();
	m_videoChecked.clear();
	// 탭을 바꾸면 배우 선택도 풂 (다른 화면에서 배우를 열어 배우 탭으로 올 때만 그 배우를 고름 - GoToActor)
	m_actorSel = -1;
	m_actorSelName = m_gotoActorName;
	m_gotoActorName.Empty();
	ApplyTabPageSize();   // 탭마다 따로 저장한 페이지당 개수
	m_catSelKind = -1;
	m_catSelValue.Empty();

	// 이전 탭의 상세 상태를 모두 비움 (제작사 메모 · 링크 · 레이블/제작사 카드 · 출연 배우 카드 · 이름 줄 · 미리보기)
	SetNamedMemoTarget(0, CString());
	if (m_namedLinks.GetSafeHwnd())
		m_namedLinks.SetUrls({});
	UpdateLabelStrip(CString(), CString());   // m_stripForActor 도 해제
	m_namedActors = false;
	m_stripActors.clear();
	if (m_actorStrip.GetSafeHwnd())
		m_actorStrip.SetCount(0);
	ShowDetails(-1);   // 영상 상세 칸 · 이름 줄(직접 그리기 해제) · 미리보기 · 태그 아래 배우 카드
	UpdateModeButtons();
	m_zoomSlider.SetPos(m_zoom[ZoomSlot()]);
	SetupActorCards();   // 탭마다 확대 단계가 다름

	UpdateCategoryHeader();
	UpdateLeftPane();
	RebuildCategories();
	if (IsActorGridMode())
	{
		ShowDetails(-1);
		ShowActorInfo(SelectedActorIndex());
	}
	else if (IsCategoryListMode())
	{
		ShowDetails(-1);
		ShowNamedInfo(-1);
	}

	CRect client;
	GetClientRect(&client);
	LayoutControls(client.Width(), client.Height());
	ApplyFilter();
	// 탭을 바꾸면 목록 스크롤은 맨 위부터
	m_grid.ScrollToTop();
	m_actorGrid.ScrollToTop();
	m_catGrid.ScrollToTop();
	if (m_listCat.GetSafeHwnd() && m_listCat.GetItemCount() > 0)
		m_listCat.EnsureVisible(0, FALSE);
}

// --- 스튜디오/태그 격자 데이터 제공 (행 = m_catRows) ---

// ---------------------------------------------------------------------------
// 목록 / 격자(썸네일) 표시

void CRuliTissueDlg::OnViewStyleChanged(UINT nID)
{
	const bool grid = (nID == IDC_RADIO_GRIDVIEW);
	if (grid == m_gridView)
		return;
	SetGridView(grid);
	AfxGetApp()->WriteProfileInt(L"Settings", L"GridView", grid ? 1 : 0);
}

void CRuliTissueDlg::SetGridView(bool grid)
{
	m_gridView = grid;
	const bool listHadFocus = (GetFocus() == &m_list) || (GetFocus() == &m_grid);
	const bool catHadFocus = (GetFocus() == &m_listCat) || (GetFocus() == &m_catGrid);

	UpdateLeftPane();
	if (IsActorGridMode())
		return;
	if (IsCategoryListMode())
	{
		const int sel = m_listCat.GetNextItem(-1, LVNI_SELECTED);
		if (CatGridActive())
		{
			m_catGrid.Refresh();
			m_catGrid.OnSelectionChanged();
			if (catHadFocus) m_catGrid.SetFocus();
		}
		else
		{
			if (sel >= 0) m_listCat.EnsureVisible(sel, FALSE);
			if (catHadFocus) m_listCat.SetFocus();
		}
		return;
	}

	// 영상은 항상 격자 표시
	m_grid.Refresh();
	m_grid.OnSelectionChanged();
	if (listHadFocus) m_grid.SetFocus();
}

// ---------------------------------------------------------------------------
// 격자 보기 데이터 제공 (IVideoGridOwner)

void CRuliTissueDlg::BuildMergedView(bool apply)
{
	m_gridRows.clear();
	m_rowGrid.clear();
	m_gridParts.clear();
	if (!apply)
		return;
	// 1) 묶음(2개 이상) → 행들, 파트 번호 순
	std::map<CString, std::vector<std::pair<int, int>>> groups;   // 묶음 키 → (번호, 항목)
	std::vector<CString> keyOf(m_view.size());
	for (size_t r = 0; r < m_view.size(); ++r)
	{
		CString key;
		int num = 0;
		if (SplitPartName(m_lib.items[m_view[r]].path, key, num))
		{
			key.MakeLower();
			keyOf[r] = key;
			groups[key].push_back({ num, m_view[r] });
		}
	}
	// 2) 정렬된 순서대로, 묶음은 처음 나온 자리에 전부(번호 순) 붙임
	std::vector<int> order;
	order.reserve(m_view.size());
	std::set<CString> done;
	std::vector<std::pair<size_t, size_t>> cards;   // (시작 행, 행 수)
	for (size_t r = 0; r < m_view.size(); ++r)
	{
		const CString& key = keyOf[r];
		auto git = key.IsEmpty() ? groups.end() : groups.find(key);
		if (git == groups.end() || git->second.size() < 2)
		{
			cards.push_back({ order.size(), 1 });
			order.push_back(m_view[r]);
			continue;
		}
		if (!done.insert(key).second)
			continue;   // 이미 첫 파트 자리에 붙임
		auto list = git->second;
		std::stable_sort(list.begin(), list.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
		cards.push_back({ order.size(), list.size() });
		for (const auto& pr : list)
			order.push_back(pr.second);
	}
	m_view.swap(order);
	// 3) 칸 표
	m_rowGrid.assign(m_view.size(), -1);
	for (size_t g = 0; g < cards.size(); ++g)
	{
		const int start = static_cast<int>(cards[g].first), n = static_cast<int>(cards[g].second);
		m_gridRows.push_back(start);
		std::vector<int> parts;
		for (int k = 0; k < n; ++k)
		{
			m_rowGrid[start + k] = static_cast<int>(g);
			parts.push_back(start + k);
		}
		if (n >= 2)
			m_gridParts[static_cast<int>(g)] = std::move(parts);
	}
}

int CRuliTissueDlg::GridRowOf(int g) const
{
	if (m_gridRows.empty())
		return g;
	return (g >= 0 && g < static_cast<int>(m_gridRows.size())) ? m_gridRows[g] : -1;
}

int CRuliTissueDlg::GridIdxOf(int row) const
{
	if (m_gridRows.empty())
		return row;
	return (row >= 0 && row < static_cast<int>(m_rowGrid.size())) ? m_rowGrid[row] : -1;
}

int CRuliTissueDlg::PartZoneAt(int g, const CRect& card, CPoint pt) const
{
	auto it = m_gridParts.find(g);
	if (it == m_gridParts.end() || card.Width() <= 0)
		return -1;
	if (VideoPortraitActive())
		return -1;   // [패키지]: 파트 고르기는 팝업된 [격자] 카드에서 (패키지 카드에는 파트 칸 없음)
	const CRect img(card.left, card.top, card.right, VideoImageCardActive() ? card.bottom : card.top + m_vcardImgH);   // DrawVideoCard 의 이미지 영역 ([세로] 격자 · [월 모드] = 카드 전체)
	if (!img.PtInRect(pt))
		return -1;
	const int n = static_cast<int>(it->second.size());
	return (std::min)(n - 1, (std::max)(0, static_cast<int>((pt.x - img.left) * n / img.Width())));
}

int CRuliTissueDlg::GridHitPart(int g, const CRect& card, CPoint pt)
{
	if (CheckKeyDown())
		return kVideoCheckPart;   // Ctrl + 클릭 = 카드 어디를 눌러도 체크 (마우스를 올리면 빈 체크 칸이 보임)
	if (VideoLabelActive())
	{
		const LabelCols cols = LabelColumns(card);
		CRect check = cols.check;   // [레이블]: 줄 왼쪽 체크 칸
		check.InflateRect(DX(4), DX(4));
		if (check.PtInRect(pt))
			return kVideoCheckPart;
		if (cols.actors.PtInRect(pt))
		{
			const std::vector<LabelChip> chips = LabelActorChips(GridRowOf(g), cols.actors);
			for (size_t i = 0; i < chips.size(); ++i)
				if (chips[i].rc.PtInRect(pt))
					return kLabelActorPart + static_cast<int>(i);   // 출연 배우 칩 (카드 팝업 · 더블클릭)
		}
		return 0;
	}
	// 왼쪽 위 체크 칸이 먼저 (분할 파트 칸 위에 겹쳐도)
	CRect check = ActorCheckRect(card);
	check.InflateRect(3, 3);
	if (check.PtInRect(pt))
		return kVideoCheckPart;
	const int z = PartZoneAt(g, card, pt);
	return z >= 0 ? z + 1 : 0;
}

bool CRuliTissueDlg::GridClick(int g, const CRect& card, CPoint pt)
{
	if (GridHitPart(g, card, pt) == kVideoCheckPart)
	{
		ToggleVideoCheck(g);   // 영상 카드 왼쪽 위 체크 칸
		return true;
	}
	const int z = PartZoneAt(g, card, pt);
	if (z < 0)
		return false;
	SelectViewRow(m_gridParts[g][z]);   // 누른 칸의 파트
	return true;
}

int CRuliTissueDlg::GridGetCount()
{
	if (YearViewActive() || VideoListActive())
		return 0;   // 연도별 보기 · 영상 탭 [리스트] 보기: 격자는 도구줄(머리 영역)만
	return m_gridRows.empty() ? static_cast<int>(m_view.size()) : static_cast<int>(m_gridRows.size());
}

int CRuliTissueDlg::GridGetSel()
{
	return GridIdxOf(GetSelectedRow());   // 합쳐 보기: 파트를 골라도 그 카드
}

void CRuliTissueDlg::GridSetSel(int g)
{
	// 격자 칸 → 행 (합쳐 보기에서 같은 카드의 다른 파트를 이미 골랐으면 그대로)
	if (!m_gridRows.empty() && g >= 0 && GridIdxOf(GetSelectedRow()) == g)
	{
		m_grid.OnSelectionChanged();
		return;
	}
	SelectViewRow(GridRowOf(g));
}

void CRuliTissueDlg::SelectViewRow(int row)
{
	if (row < 0 || row >= static_cast<int>(m_view.size()))
		return;
	// 선택 상태는 (숨겨진) 목록 컨트롤이 관리 → 기존 선택 처리 그대로 사용
	m_list.SetItemState(row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
	m_list.EnsureVisible(row, FALSE);
	m_grid.OnSelectionChanged();
}

void CRuliTissueDlg::GridGetItem(int g, int& image, CString& name, CString& release, CString& memo)
{
	const int row = GridRowOf(g);
	if (row < 0 || row >= static_cast<int>(m_view.size()))
	{
		image = 0;
		return;
	}
	const int idx = m_view[row];
	const VideoItem& v = m_lib.items[idx];
	image = GetThumbIndex(idx);
	name = v.title.IsEmpty() ? v.FileName() : v.title;   // 제목이 있으면 제목
	release = v.pending ? CString(L"● 임시 (정보 저장 전)") : v.release;   // 발매일 (날짜만, 없으면 빈 줄)
	memo.Empty();   // 영상 메모 기능 삭제
}

void CRuliTissueDlg::GridActivate(int /*row*/)
{
	OnBnClickedOpenDefault();
}

void CRuliTissueDlg::GridKey(UINT vk)
{
	HandleListKey(vk);
}

int CRuliTissueDlg::AddThumbnail(CImage* src, LPCWSTR text)
{
	CClientDC screen(this);
	CDC mem;
	mem.CreateCompatibleDC(&screen);
	CBitmap bmp;
	bmp.CreateCompatibleBitmap(&screen, m_thumbW, m_thumbH);
	CBitmap* oldBmp = mem.SelectObject(&bmp);

	mem.FillSolidRect(0, 0, m_thumbW, m_thumbH, kThumbBackColor);   // 이미지 여백 / "이미지 없음" 배경

	if (src && !src->IsNull() && src->GetWidth() > 0 && src->GetHeight() > 0)
	{
		// 비율 유지하여 칸에 맞춤
		const double scale = (std::min)(static_cast<double>(m_thumbW) / src->GetWidth(),
		                                static_cast<double>(m_thumbH) / src->GetHeight());
		const int w = (std::max)(1, static_cast<int>(src->GetWidth() * scale + 0.5));
		const int h = (std::max)(1, static_cast<int>(src->GetHeight() * scale + 0.5));
		const int x = (m_thumbW - w) / 2;
		const int y = (m_thumbH - h) / 2;
		mem.SetStretchBltMode(HALFTONE);
		::SetBrushOrgEx(mem.GetSafeHdc(), 0, 0, nullptr);
		src->Draw(mem.GetSafeHdc(), CRect(x, y, x + w, y + h));
	}
	else if (text)
	{
		CFont* oldFont = mem.SelectObject(GetFont());
		mem.SetBkMode(TRANSPARENT);
		mem.SetTextColor(RGB(150, 150, 150));
		CRect rc(0, 0, m_thumbW, m_thumbH);
		TextFB::DrawFmt(&mem, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		mem.SelectObject(oldFont);
	}

	mem.SelectObject(oldBmp);
	return m_thumbs.Add(&bmp, static_cast<CBitmap*>(nullptr));
}

int CRuliTissueDlg::GetThumbIndex(int idx)
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
		return 0;

	const CString key = CVideoLibrary::MakeKey(m_lib.items[idx].path);
	auto it = m_thumbIndex.find(key);
	if (it != m_thumbIndex.end())
		return it->second;

	// 메모리 사용을 제한하기 위해 캐시가 너무 커지면 비움
	if (m_thumbIndex.size() > 1500)
	{
		m_thumbs.Remove(-1);
		m_thumbIndex.clear();
		AddThumbnail(nullptr, L"이미지 없음");
		m_list.Invalidate(FALSE);   // 이미 받아간 인덱스가 무효가 되므로 다시 그림
		m_grid.Invalidate(FALSE);
		m_actorGrid.Invalidate(FALSE);
		m_catGrid.Invalidate(FALSE);
	}

	int image = 0;
	const CString file = FindImageFor(m_lib.items[idx].path);
	if (!file.IsEmpty())
	{
		CImage src;
		if (LoadImageFileSfw(src, file))   // SFW: 모자이크
			image = AddThumbnail(&src, nullptr);
	}
	m_thumbIndex[key] = image;
	return image;
}

void CRuliTissueDlg::ResetThumbnails()
{
	m_thumbs.Remove(-1);
	m_thumbIndex.clear();
	m_actorPortraits.clear();   // 배우 사진이 바뀌었을 수 있음
	m_shotThumbs.clear();       // 영상 스크린샷 (SFW 전환 등)
	ClearVideoCovers();         // 영상 이미지가 추가/변경됐을 수 있음
	m_studioLogos.clear();      // 스튜디오 이미지가 바뀌었을 수 있음
	m_logoMarks.clear();
	AddThumbnail(nullptr, L"이미지 없음");
	m_grid.Invalidate(FALSE);
	m_actorGrid.Invalidate(FALSE);
	m_catGrid.Invalidate(FALSE);
}

void CRuliTissueDlg::OnLvnGetDispInfo(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLVDISPINFO* p = reinterpret_cast<NMLVDISPINFO*>(pNMHDR);
	LVITEM& it = p->item;
	*pResult = 0;

	const bool valid = (it.iItem >= 0 && it.iItem < static_cast<int>(m_view.size()));

	// 이미지 없음 ([리스트]는 글자만) - 예전에는 여기서 썸네일 파일을 바로 읽어서(줄마다 디스크 · 이미지 해독) 스크롤이 매우 느렸음
	if (it.mask & LVIF_IMAGE)
		it.iImage = I_IMAGENONE;
	if (it.mask & LVIF_STATE)
	{
		// [리스트] 첫 열 체크 칸 = 영상 카드 체크 (m_videoChecked)
		it.state = INDEXTOSTATEIMAGEMASK((valid && IsItemChecked(m_view[it.iItem])) ? 2 : 1);
		it.stateMask = LVIS_STATEIMAGEMASK;
	}

	if (!(it.mask & LVIF_TEXT) || it.cchTextMax <= 0)
		return;
	if (!valid)
	{
		it.pszText[0] = 0;
		return;
	}

	const VideoItem& v = m_lib.items[m_view[it.iItem]];
	CString s;
	switch (it.iSubItem)
	{
	case LC_COVER:   break;   // 커버는 직접 그림 (OnNmCustomDrawList)
	case LC_CODE:
		// [리스트]에서는 직접 그림 (굵은 큰 글꼴 + 회색 순번 - OnNmCustomDrawList), 숨긴 목록(격자 보기)일 때만 글자
		if (!VideoListActive())
		{
			s = v.code;
			const CString part = ListPartLabel(m_view[it.iItem]);
			if (!part.IsEmpty())
				s = s.IsEmpty() ? part : (s + L" " + part);
		}
		break;
	case LC_RELEASE: s = v.pending ? CString(L"● 임시") : v.release; break;
	case LC_RATING:  break;   // 별은 직접 그림 (OnNmCustomDrawList)
	case LC_DURATION:
		if (VideoListActive())   // 보이는 줄만 요청됨 → 읽어 오면 다시 그림 (OnCardMediaReady)
			if (const CMediaInfoLabel::Info* mi = CardMediaInfo(v.path))
				if (mi->ok && mi->duration100ns)
				{
					// 시:분:초 (예: 2:03:45, 1시간 미만도 0:45:12)
					const ULONGLONG sec = mi->duration100ns / 10000000ULL;
					s.Format(L"%llu:%02llu:%02llu", sec / 3600, (sec / 60) % 60, sec % 60);
				}
		break;
	case LC_STUDIO:
	{
		// 제작사 / 레이블 (있는 것만)
		CString st = v.studio, lb = v.label;
		st.Trim();
		lb.Trim();
		s = (!st.IsEmpty() && !lb.IsEmpty()) ? (st + L" / " + lb) : (st.IsEmpty() ? lb : st);
		break;
	}
	case LC_PLAY:    if (v.playCount > 0) s.Format(L"%d", v.playCount); break;
	case LC_ACTORS:  s = v.actors; break;
	case LC_TAGS:    break;   // 칩으로 직접 그림 (OnNmCustomDrawList)
	}
	_tcsncpy_s(it.pszText, it.cchTextMax, s, _TRUNCATE);
}

void CRuliTissueDlg::OnLvnItemChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLISTVIEW* p = reinterpret_cast<NMLISTVIEW*>(pNMHDR);
	*pResult = 0;

	if ((p->uChanged & LVIF_STATE) &&
		(p->uNewState & LVIS_SELECTED) && !(p->uOldState & LVIS_SELECTED) &&
		p->iItem >= 0 && p->iItem < static_cast<int>(m_view.size()))
	{
		const int idx = m_view[p->iItem];
		if (idx != m_curItem)
		{
			CommitDetails();
			ShowDetails(idx);
		}
		if (m_yearView.GetSafeHwnd() && m_yearView.IsWindowVisible())
			m_yearView.SetSelected(p->iItem);   // 연도별 보기의 선택 표시도
	}

	if (p->uChanged & LVIF_STATE)
	{
		if ((p->uNewState & LVIS_SELECTED) && !(p->uOldState & LVIS_SELECTED))
			m_grid.OnSelectionChanged();   // 선택 항목이 보이도록 스크롤
		else
			m_grid.Invalidate(FALSE);
	}
}

void CRuliTissueDlg::OnLvnColumnClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	// [리스트] 열 제목 클릭: 그 열 기준 정렬 (같은 열이면 방향만 바꿈) - 정렬 콤보 · 방향 버튼도 같이
	NMLISTVIEW* p = reinterpret_cast<NMLISTVIEW*>(pNMHDR);
	const int col = (p->iSubItem >= 0 && p->iSubItem < LC_COUNT) ? kListSort[p->iSubItem] : m_sortColumn;
	if (col < 0)
	{
		*pResult = 0;
		return;   // 커버 열: 정렬 없음
	}
	if (col == m_sortColumn)
		m_sortAsc = !m_sortAsc;
	else
	{
		m_sortColumn = col;
		m_sortAsc = !SortDescFirst(col);
	}
	ResetCurPage();
	UpdateSortArrows();
	UpdateSortUI();
	ApplyFilter();
	*pResult = 0;
}

void CRuliTissueDlg::OnLvnKeyDown(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLVKEYDOWN* k = reinterpret_cast<NMLVKEYDOWN*>(pNMHDR);
	HandleListKey(k->wVKey);
	*pResult = 0;
}

void CRuliTissueDlg::HandleListKey(UINT vk)
{
	const bool ctrl = (::GetKeyState(VK_CONTROL) & 0x8000) != 0;
	switch (vk)
	{
	case VK_DELETE: OnBnClickedDelete(); break;
	case VK_F2:     OnBnClickedRename(); break;
	case VK_F5:     OnBnClickedRefresh(); break;
	case VK_SPACE:  OnBnClickedOpenDefault(); break;
	case 'F':       if (ctrl) { m_editSearch.SetFocus(); m_editSearch.SetSel(0, -1); } break;
	case 'A':       if (ctrl && CheckAllCount() > 0) OnCheckAll(); break;   // Ctrl+A: 지금 페이지 영상 모두 체크
	case VK_BACK:   if (!m_drill.IsEmpty()) BackToList(); break;
	}
}

void CRuliTissueDlg::OnNmDblclkList(NMHDR* pNMHDR, LRESULT* pResult)
{
	// 더블클릭: 기본 플레이어(파일 연결 프로그램)로 열기
	NMITEMACTIVATE* p = reinterpret_cast<NMITEMACTIVATE*>(pNMHDR);
	if (p->iItem >= 0 && p->iItem < static_cast<int>(m_view.size()))
		OnBnClickedOpenDefault();
	*pResult = 0;
}

// ---------------------------------------------------------------------------
// 상세 정보 (별점 / 태그 / 메모)

// ---------------------------------------------------------------------------
// 배우 관리 / 선택

void CRuliTissueDlg::OnBnClickedSettings()
{
	CommitDetails();
	CSettingsDlg dlg(m_lib, this);
	dlg.m_startPage = m_settingsStartPage;   // [플러그인 관리...] 로 열면 [플러그인] 탭
	m_settingsStartPage = -1;
	dlg.m_onDeleteDb = [this](int mask) { DeleteDb(mask); };

	dlg.m_onMakePreviews = [this, &dlg]() { MakeAllPreviews(&dlg); };

	dlg.m_onDeletePreviews = [this, &dlg]() { DeleteAllPreviews(&dlg); };
	dlg.m_onCleanPreviews = [this, &dlg]() { CleanOrphanPreviews(&dlg); };

	dlg.m_onRegenPreviews = [this, &dlg]() { MakeAllPreviews(&dlg, true); };
	dlg.m_onStopPreviews = [this]() { StopPreviews(); };
	dlg.m_isPreviewBusy = [this]() { return m_prevBusy && !m_prevStopped; };
	dlg.m_onExportList = [this, &dlg](int what) { ExportListText(what, &dlg); };
	dlg.m_onImportList = [this, &dlg](int what) { ImportListText(what, &dlg); };
	dlg.m_cardMedia = m_showCardMedia;
	dlg.m_sfw = IsSfwMosaic();
	dlg.m_mergeParts = m_mergeParts;
	dlg.m_ratingMode = CStarRatingCtrl::RatingMode();
	dlg.m_censorLang = CVideoLibrary::CensorLang();
	dlg.m_detailLeft = m_detailLeft;
	dlg.m_detailStrip = m_detailStripMode;
	dlg.m_shotCols = m_shotCols;
	const int savedTheme = Theme::Find(AfxGetApp()->GetProfileString(L"Settings", L"Theme", L"Slate"));   // 저장된 테마 (다시 시작 전이면 지금 화면과 다를 수 있음)
	dlg.m_themeIndex = (savedTheme >= 0) ? savedTheme : Theme::Current();
	const INT_PTR result = dlg.DoModal();
	if (result == IDOK && m_homeOn)
		BuildHomeData(false);   // 설정 [홈] (줄 · 순서 · 카드 수 · 배너 · 한눈에 보기) - SFW 등으로 커버를 버리면 다시 그릴 때 새로 읽음
	if (result == IDOK && dlg.m_sfw != IsSfwMosaic())
	{
		// SFW: 배우 · 영상 이미지 모자이크 켜기/끄기 → 읽어 둔 이미지를 모두 버리고 다시 읽음
		SetSfwMosaic(dlg.m_sfw);
		AfxGetApp()->WriteProfileInt(L"Settings", L"Sfw", dlg.m_sfw ? 1 : 0);
		CWaitCursor wait;
		ResetThumbnails();   // 영상 카드 이미지 · 썸네일 · 배우 사진 캐시
		if (m_actorStrip.GetSafeHwnd()) m_actorStrip.Invalidate(FALSE);
		if (m_labelStrip.GetSafeHwnd()) m_labelStrip.Invalidate(FALSE);
		// 지금 보이는 미리보기 · 출연작 화면 사진도 다시
		if (IsActorGridMode())
			ShowActorInfo(SelectedActorIndex());
		else if (m_curItem >= 0)
			UpdatePreview(m_curItem);
		if (DrillHeaderShown())
			UpdateDrillHeader();
	}
	if (result == IDOK && dlg.m_ratingMode != CStarRatingCtrl::RatingMode())
	{
		// 별점 체계: 입력 단위 · 숫자 표시만 바뀜 (저장된 값은 반 별 단위 그대로 - 7 = 3.5점 = 7/10)
		CStarRatingCtrl::SetRatingMode(dlg.m_ratingMode);
		AfxGetApp()->WriteProfileInt(L"Settings", L"RatingMode", CStarRatingCtrl::RatingMode());
		AfxGetApp()->WriteProfileInt(L"Settings", L"RatingHalf", CStarRatingCtrl::HalfStep() ? 1 : 0);   // 예전 버전 호환
		Invalidate(FALSE);   // 별점 칸 숫자 · 카드 리본
		if (m_grid.GetSafeHwnd()) m_grid.Invalidate(FALSE);
		if (m_actorGrid.GetSafeHwnd()) m_actorGrid.Invalidate(FALSE);
		if (m_starRating.GetSafeHwnd()) m_starRating.Invalidate(FALSE);
	}
	if (result == IDOK && dlg.m_censorLang != CVideoLibrary::CensorLang())
	{
		// 검열 정보 표시 언어 → 영상 카드의 검열 글자 (영상 상세 콤보는 항상 한글)
		CVideoLibrary::SetCensorLang(dlg.m_censorLang);
		AfxGetApp()->WriteProfileInt(L"Settings", L"CensorLang", dlg.m_censorLang);
		if (m_grid.GetSafeHwnd())
			m_grid.Invalidate(FALSE);
	}
	if (result == IDOK && dlg.m_cardMedia != m_showCardMedia)
	{
		m_showCardMedia = dlg.m_cardMedia;
		AfxGetApp()->WriteProfileInt(L"Settings", L"CardMediaInfo", m_showCardMedia ? 1 : 0);
		if (!m_showCardMedia)
			StopCardMediaThread();   // 읽고 있던 대기열 멈춤 (이미 읽은 정보는 남겨 둠 → 다시 켜면 바로 표시)
		if (m_grid.GetSafeHwnd())
			m_grid.Invalidate(FALSE);
	}
	if (result == IDOK && dlg.m_detailLeft != m_detailLeft)
	{
		// 상세 화면 위치 (왼쪽 / 오른쪽) → 다시 배치
		m_detailLeft = dlg.m_detailLeft;
		AfxGetApp()->WriteProfileInt(L"Settings", L"DetailLeft", m_detailLeft ? 1 : 0);
		UpdateDetailBar();   // 접기 바 화살표 방향
		if (m_layoutReady)
		{
			CRect client;
			GetClientRect(&client);
			LayoutControls(client.Width(), client.Height());
			RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);   // 양쪽이 바뀌었으므로 전체
		}
	}
	if (result == IDOK && dlg.m_mergeParts != m_mergeParts)
	{
		// 분할 영상 합쳐서 보기 켜기 / 끄기 → 격자 칸 다시 (선택한 영상은 유지)
		m_mergeParts = dlg.m_mergeParts;
		AfxGetApp()->WriteProfileInt(L"Settings", L"MergeParts", m_mergeParts ? 1 : 0);
		m_overlayFade.clear();   // 격자 칸 번호가 바뀜
		ApplyFilter();
		MarkCategoriesDirty();   // 배우 · 제작사 · 태그 · 컬렉션 카드의 영상 수도 다시 셈 (묶음 = 1편)
	}
	if (result == IDOK && dlg.m_shotCols != m_shotCols)
	{
		// 스크린샷 가로 배치 수 → 칸 크기 다시 계산
		m_shotCols = dlg.m_shotCols;
		AfxGetApp()->WriteProfileInt(L"Settings", L"ShotCols", m_shotCols);
		m_shotCardW = m_shotCardH = 0;
		if (m_layoutReady)
		{
			CRect client;
			GetClientRect(&client);
			LayoutControls(client.Width(), client.Height());
		}
	}
	if (result == IDOK && dlg.m_detailStrip != m_detailStripMode)
	{
		// 영상 상세 태그 아래: 출연 배우 카드 ↔ 영상 스크린샷
		m_detailStripMode = dlg.m_detailStrip;
		AfxGetApp()->WriteProfileInt(L"Settings", L"DetailStrip", m_detailStripMode);
		UpdateLeftPane();      // 두 띠의 보이기 / 숨기기 + 다시 배치
		RefreshShotStrip();
		RefreshActorStrip();
	}
	if (result == IDOK && dlg.m_themeIndex != ((savedTheme >= 0) ? savedTheme : Theme::Current()))
	{
		// 테마: 저장만 하고 다시 시작하면 적용 (색을 컨트롤마다 만들 때 정하므로)
		Theme::SaveToSettings(dlg.m_themeIndex);
		if (dlg.m_themeIndex != Theme::Current())
		{
			CString msg;
			msg.Format(L"테마를 '%s'(으)로 바꿨습니다.\n프로그램을 다시 시작하면 적용됩니다.\n\n지금 다시 시작할까요?", Theme::Name(dlg.m_themeIndex));
			if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION) == IDYES)
			{
				theApp.m_restart = true;
				SendMessage(WM_CLOSE);   // 평소처럼 저장하고 닫음
				if (ContinueModal())
					theApp.m_restart = false;   // 닫기를 취소함 (저장 실패 확인 창에서 [아니요] 등)
			}
		}
	}
}

void CRuliTissueDlg::DeleteDb(int mask)
{
	// 설정 창 [선택한 DB 삭제]: 영상 / 배우 / 스튜디오 / 태그 (파일은 지우지 않음)
	BeginLibraryChange();   // 항목 인덱스가 바뀌기 전에 목록/상세 비움
	if (mask & CSettingsDlg::DB_VIDEO)
		m_lib.items.clear();   // 저장한 정보 + 임시 항목 (다시 스캔하면 임시 항목으로)
	if (mask & CSettingsDlg::DB_ACTOR)
	{
		m_lib.actors.clear();
		for (VideoItem& v : m_lib.items)   // 영상의 배우 지정도 지워야 다시 생기지 않음
		{
			v.actors.Empty();
			v.actorAliases.Empty();
		}
	}
	if (mask & CSettingsDlg::DB_SERIES)
		m_lib.ClearSeriesDb();   // 품번 DB (제작사 · 제작사 없음 항목) + 영상의 시리즈 칸 - 영상의 품번은 그대로
	if (mask & CSettingsDlg::DB_STUDIO)
	{
		if (!(mask & CSettingsDlg::DB_SERIES))
			m_lib.MoveStudioSeriesToLoose();   // 제작사만 지움 → 제작사 아래 품번 항목은 제작사 없는 항목으로 남김
		m_lib.studios.clear();
		m_lib.labelInfos.clear();   // 레이블은 제작사 하위
		for (VideoItem& v : m_lib.items)
		{
			v.studio.Empty();
			v.label.Empty();
		}
	}
	if (mask & CSettingsDlg::DB_TAG)
	{
		m_lib.tagInfos.clear();
		for (VideoItem& v : m_lib.items)
			v.tags.Empty();
	}
	if (mask & (CSettingsDlg::DB_STUDIO | CSettingsDlg::DB_SERIES))
		m_lib.RefreshDerivedLabels();   // 영상 레이블 = 품번 DB 의 레이블
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);

	// 화면 갱신
	ResetThumbnails();
	m_actorSel = -1;
	m_actorSelName.Empty();
	m_catSelKind = -1;
	m_catSelValue.Empty();
	if (m_mode != MODE_VIDEO && !m_drill.IsEmpty())
	{
		BackToList();
		return;
	}
	RebuildCategories();
	ApplyFilter();
	if (IsActorGridMode())
		ShowActorInfo(-1);
	UpdateStatus();
}

void CRuliTissueDlg::OnBnClickedTools()
{
	// [관리 도구 ▾] → 파일 관리 · 영상 검사 (유틸리티 - 열린 채로 다시 누르면 닫힘)
	if (DarkMenu::ClosedByClickOn(GetDlgItem(IDC_BTN_TOOLS)->GetSafeHwnd()))
		return;
	CMenu menu;
	menu.CreatePopupMenu();
	menu.AppendMenu(MF_STRING, ID_MANAGE_FILES,   L"파일 관리...");
	menu.AppendMenu(MF_STRING, ID_MANAGE_CHECK,   L"영상 검사...");
	menu.AppendMenu(MF_STRING, ID_MANAGE_DUPS,    L"중복 파일 검사...");
	menu.AppendMenu(MF_STRING, ID_MANAGE_STORAGE, L"저장 공간...");
	AppendPluginMenu(menu, L"tool", std::vector<int>());   // [플러그인 ▸]: 관리 도구 플러그인 + 플러그인 관리...
	CRect rc;
	GetDlgItem(IDC_BTN_TOOLS)->GetWindowRect(&rc);
	DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_LEFTBUTTON, rc.left, rc.bottom, this);
}

void CRuliTissueDlg::OpenVideoCheck(const std::vector<int>* items)
{
	if (!m_pCheckDlg)
	{
		m_pCheckDlg = new CVideoCheckDlg(this);
		if (!m_pCheckDlg->CreateModeless(this))
		{
			delete m_pCheckDlg;
			m_pCheckDlg = nullptr;
			return;
		}
	}
	m_pCheckDlg->ShowAndActivate();
	if (!items)
		return;
	std::vector<CString> paths;
	int offline = 0;
	for (int i : *items)
	{
		if (i < 0 || i >= static_cast<int>(m_lib.items.size()))
			continue;
		if (IsItemOffline(i)) { ++offline; continue; }   // 연결 안 된 이동식 디스크
		paths.push_back(m_lib.items[i].path);
	}
	m_pCheckDlg->AddVideos(paths);
	if (offline > 0 && paths.empty())
		m_pCheckDlg->MessageBox(L"연결되지 않은 이동식 디스크의 영상은 검사할 수 없습니다.", L"영상 검사", MB_ICONINFORMATION);
}

void CRuliTissueDlg::OnManageDups()
{
	// 중복 파일 검사 창 (같은 크기 · 같은 품번 묶음, 체크한 파일은 휴지통 + DB 삭제)
	CommitDetails();
	CDupCheckDlg dlg(m_lib, this);
	dlg.m_isOffline = [this](int item) { return IsItemOffline(item); };
	dlg.m_findImage = [](const CString& path) { return FindImageFor(path); };
	dlg.m_remove = [this](const std::vector<CString>& paths) { return RemoveVideoFiles(paths); };
	dlg.m_replace = [this](int target, int source) { return ReplaceVideoFile(target, source); };
	dlg.DoModal();
}

void CRuliTissueDlg::OnManageStorage()
{
	OpenStorage(CString());
}

CString CRuliTissueDlg::ActorStorageText(const CString& actorName) const
{
	// 그 배우 영상이 등록 폴더마다 몇 개 있는지 - 이름은 드라이브(D:)로, 같은 드라이브에 등록 폴더가 둘 이상이면 폴더 경로로
	if (actorName.IsEmpty() || m_lib.folders.empty())
		return CString();
	const std::map<CString, int> nameIndex = m_lib.ActorNameIndex();
	CString key = actorName;
	key.MakeLower();
	std::vector<int> perRoot(m_lib.folders.size(), 0);
	int other = 0;
	for (const VideoItem& v : m_lib.items)
	{
		bool hit = false;
		for (const CString& n : CVideoLibrary::SplitList(v.actors))
			if (m_lib.ActorKeyOf(nameIndex, n) == key)
			{
				hit = true;
				break;
			}
		if (!hit)
			continue;
		int root = -1;
		for (size_t r = 0; r < m_lib.folders.size() && root < 0; ++r)
			if (CVideoLibrary::IsUnder(v.path, m_lib.folders[r]))
				root = static_cast<int>(r);
		if (root >= 0)
			++perRoot[root];
		else
			++other;
	}
	auto driveOf = [](const CString& p) { wchar_t d[MAX_PATH] = {}; wcsncpy_s(d, p, _TRUNCATE); ::PathStripToRootW(d); CString s(d); s.TrimRight(L'\\'); return s.MakeUpper(); };
	std::map<CString, int> driveRoots;   // 드라이브 → 영상이 있는 등록 폴더 수
	for (size_t r = 0; r < perRoot.size(); ++r)
		if (perRoot[r] > 0)
			++driveRoots[driveOf(m_lib.folders[r])];
	CString parts;
	int places = 0;
	for (size_t r = 0; r < perRoot.size(); ++r)
	{
		if (perRoot[r] == 0)
			continue;
		const CString d = driveOf(m_lib.folders[r]);
		const CString name = (driveRoots[d] > 1 || d.IsEmpty()) ? m_lib.folders[r] : d;
		CString t;
		t.Format(L"%s%s %d", parts.IsEmpty() ? L"" : L" · ", static_cast<LPCWSTR>(name), perRoot[r]);
		parts += t;
		++places;
	}
	if (other > 0)
	{
		CString t;
		t.Format(L"%s등록 폴더 밖 %d", parts.IsEmpty() ? L"" : L" · ", other);
		parts += t;
	}
	if (parts.IsEmpty())
		return CString();
	if (places > 1)
	{
		CString t;
		t.Format(L"%d곳 · ", places);
		parts = t + parts;
	}
	return parts;
}

void CRuliTissueDlg::OpenStorage(const CString& actor)
{
	// 저장 공간 창: 등록 폴더별 용량 트리 (TreeSize 처럼) + 영상 · 미등록 · 안 본 영상 · 재생 기록 · 별점
	//  actor: 배우 상세 "저장:" 줄 더블클릭 → 배우별 보기로 열고 그 배우를 펼침
	CommitDetails();
	StopPreviewPlayer();   // 옮길 영상의 미리보기를 쥐고 있지 않게
	StopWallPlayers();
	if (m_pkgPopup.GetSafeHwnd()) m_pkgPopup.Hide();
	if (m_castPopup.GetSafeHwnd()) m_castPopup.Hide();
	CStorageDlg dlg(m_lib, this);
	dlg.m_startActor = actor;
	dlg.m_onPlay = [this](const CString& path)
	{
		// 저장 공간 창에서 재생 = 외부 플레이어 (등록된 영상이면 재생 기록도 남김)
		for (size_t i = 0; i < m_lib.items.size(); ++i)
			if (m_lib.items[i].path.CompareNoCase(path) == 0)
			{
				OpenExternal(static_cast<int>(i));
				return;
			}
		::ShellExecuteW(m_hWnd, L"open", path, nullptr, nullptr, SW_SHOWNORMAL);
	};
	dlg.m_isBusy = [this](const CString& path) -> bool
	{
		// 스크린샷 추출 · 미리보기 만들기 중이거나 대기 중인 영상은 옮기지 않음
		if (m_shotBusy && m_shotVideoPath.CompareNoCase(path) == 0)
			return true;
		if (ShotQueuePos(path) > 0)
			return true;
		if (m_prevBusy && m_prevBusyPath.CompareNoCase(path) == 0)
			return true;
		for (const PreviewJob& j : m_prevQueue)
			if (j.path.CompareNoCase(path) == 0)
				return true;
		return false;
	};
	dlg.m_onMoved = [this](const CString& from, const CString& to, bool dir)
	{
		// 끌어다 놓기로 옮긴 뒤: DB 영상 경로 (폴더면 그 안의 영상 전부) · 미리보기 영상 · 커버 캐시 이름
		for (VideoItem& v : m_lib.items)
		{
			CString np;
			if (dir)
			{
				if (!CVideoLibrary::IsUnder(v.path, from))
					continue;
				np = to + v.path.Mid(from.GetLength());
			}
			else
			{
				if (v.path.CompareNoCase(from) != 0)
					continue;
				np = to;
			}
			const CString old = v.path;
			v.path = np;
			CarryPreviewFiles(old, np);
		}
		m_lib.Save();   // 파일은 이미 옮겨졌으므로 바로 저장 (창을 닫기 전에 프로그램이 꺼져도 맞게)
	};
	const INT_PTR res = dlg.DoModal();
	if (dlg.m_moved)
	{
		ClearVideoCovers();   // 카드 이미지 다시 (경로가 바뀜)
		const int cur = m_curItem;
		ApplyFilter();
		if (cur >= 0 && cur == m_curItem)
			ShowDetails(cur);
		if (IsActorGridMode() && m_actorInfoIdx >= 0)
			ShowActorInfo(m_actorInfoIdx);   // 배우 상세 "저장:" 줄 (모으기 뒤)
		UpdateStatus();
	}
	if (res == IDOK && !dlg.m_gotoPath.IsEmpty())
		GoToVideoPath(dlg.m_gotoPath);
}

void CRuliTissueDlg::GoToVideoPath(const CString& path)
{
	int idx = -1;
	for (size_t i = 0; i < m_lib.items.size(); ++i)
		if (m_lib.items[i].path.CompareNoCase(path) == 0)
			idx = static_cast<int>(i);
	if (idx < 0)
		return;
	if (m_playerOn)
		ExitPlayer();
	if (m_homeOn)
		ShowHome(false);   // 홈 배너 [영상 상세] · 메뉴 [영상 탭에서 보기]
	CommitDetails();
	if (m_mode != MODE_VIDEO)
		OnModeChanged(IDC_RADIO_VIDEO);
	else if (!m_drill.IsEmpty())
		BackToList();
	auto findRow = [&]() -> int
	{
		for (size_t r = 0; r < m_view.size(); ++r)
			if (m_view[r] == idx)
				return static_cast<int>(r);
		return -1;
	};
	int row = findRow();
	if (row < 0)
	{
		// 검색어 · 장르 칩 때문에 안 보이면 풀고, 그 영상이 있는 페이지를 찾음
		CString q;
		m_editSearch.GetWindowText(q);
		if (!q.IsEmpty())
			m_editSearch.SetWindowText(L"");
		for (CString& s : m_genreSel)
			s.Empty();
		const int keepPage = m_pageVideoMain;
		ApplyFilter();
		row = findRow();
		for (int p = 0; row < 0 && p < PageCount(m_totalVideo, m_pageSizes[MODE_VIDEO]); ++p)
		{
			m_pageVideoMain = p;
			ApplyFilter();
			row = findRow();
		}
		if (row < 0)
		{
			m_pageVideoMain = keepPage;
			ApplyFilter();
		}
		UpdatePager();
	}
	if (row < 0)
	{
		AfxMessageBox(L"영상 탭 목록에서 그 영상을 찾지 못했습니다.", MB_ICONINFORMATION);
		return;
	}
	SelectViewRow(row);
	if (VideoListActive())
		m_list.EnsureVisible(row, FALSE);
	else
		m_grid.EnsureVisible(GridIdxOf(row));
	if (VideoListActive())
		m_list.SetFocus();
	else
		m_grid.SetFocus();
}

// ---------------------------------------------------------------------------
// 플러그인 (외부 프로그램 - PluginHost.h)

std::vector<CString> CRuliTissueDlg::RemoveVideoFiles(const std::vector<CString>& paths)
{
	// 파일은 휴지통으로 (되살릴 수 있음), 휴지통으로 보낸 파일은 DB 항목도 삭제 + 그 영상의 미리보기 영상도 지움
	std::vector<CString> failed;
	if (paths.empty())
		return failed;
	CommitDetails();
	StopPreviewPlayer();   // 재생 중인 미리보기 · 파일 잠김 방지
	BeginLibraryChange();
	for (const CString& p : paths)
	{
		if (::PathFileExistsW(p))
		{
			std::vector<wchar_t> from(p.GetString(), p.GetString() + p.GetLength());
			from.push_back(L'\0');
			from.push_back(L'\0');   // 이중 NULL 종료
			SHFILEOPSTRUCTW op = {};
			op.hwnd = m_hWnd;
			op.wFunc = FO_DELETE;
			op.pFrom = from.data();
			op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
			::SHFileOperationW(&op);
			if (::PathFileExistsW(p))
			{
				failed.push_back(p);   // 사용 중 · 권한 없음 → DB 는 그대로
				continue;
			}
		}
		for (size_t i = m_lib.items.size(); i-- > 0;)
		{
			if (m_lib.items[i].path.CompareNoCase(p) != 0)
				continue;
			const CString prev = PreviewFileOf(static_cast<int>(i));
			if (!prev.IsEmpty())
				::DeleteFileW(prev);
			m_lib.items.erase(m_lib.items.begin() + i);
		}
		CString key = p;
		key.MakeLower();
		m_videoChecked.erase(key);
	}
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	m_catsDirty = true;
	ApplyFilter();
	MarkCategoriesDirty();
	return failed;
}

CString CRuliTissueDlg::ReplaceVideoFile(int target, int source)
{
	// 중복 파일 검사 [이 파일로 바꾸기]: source 파일을 target 영상 자리(같은 폴더 · 같은 이름)로 옮기고 target 의 원래 파일은 휴지통으로
	//  - DB: target 항목(제목 · 배우 · 태그 · 별점 …)은 그대로 두고 경로 · 크기 · 수정일만 새 파일로, source 항목은 삭제
	//  - 확장자는 새 파일 것 (A.mp4 + B.mkv → A.mkv), 미리보기 영상은 둘 다 지움 (내용이 바뀜)
	//  - 순서: 새 파일을 대상 폴더의 임시 이름으로 옮김 → 원래 파일 휴지통 → 임시 이름을 최종 이름으로 (중간에 실패하면 되돌림)
	const int n = static_cast<int>(m_lib.items.size());
	if (target < 0 || target >= n || source < 0 || source >= n || target == source)
		return L"영상을 찾을 수 없습니다.";
	if (IsItemOffline(target) || IsItemOffline(source))
		return L"연결되지 않은 이동식 디스크의 영상은 바꿀 수 없습니다.";
	const CString oldPath = m_lib.items[target].path;
	const CString srcPath = m_lib.items[source].path;
	if (!::PathFileExistsW(srcPath))
		return L"새 파일을 찾을 수 없습니다.\n" + srcPath;
	auto busy = [this](const CString& path) -> bool
	{
		if (m_shotBusy && m_shotVideoPath.CompareNoCase(path) == 0)
			return true;
		if (ShotQueuePos(path) > 0)
			return true;
		if (m_prevBusy && m_prevBusyPath.CompareNoCase(path) == 0)
			return true;
		for (const PreviewJob& j : m_prevQueue)
			if (j.path.CompareNoCase(path) == 0)
				return true;
		return false;
	};
	if (busy(oldPath) || busy(srcPath))
		return L"스크린샷을 뽑거나 미리보기를 만드는 중(또는 대기 중)인 영상입니다. 끝난 뒤에 다시 하세요.";

	CString stem = oldPath;
	::PathRemoveExtensionW(stem.GetBuffer());
	stem.ReleaseBuffer();
	const CString newExt = ::PathFindExtensionW(srcPath);
	const CString newPath = stem + newExt;
	const bool inPlace = (newPath.CompareNoCase(srcPath) == 0);   // 새 파일이 이미 그 이름 (같은 폴더의 A.mp4 · A.mkv)
	if (!inPlace && newPath.CompareNoCase(oldPath) != 0 && ::PathFileExistsW(newPath))
		return L"옮길 자리에 같은 이름의 파일이 이미 있습니다.\n" + newPath;
	const CString tmpPath = stem + L".rmswap" + newExt;
	if (!inPlace && ::PathFileExistsW(tmpPath))
		return L"임시 파일이 이미 있습니다. 지우고 다시 하세요.\n" + tmpPath;

	CommitDetails();
	StopPreviewPlayer();   // 재생 중인 미리보기 · 파일 잠김 방지
	StopWallPlayers();
	if (m_pkgPopup.GetSafeHwnd()) m_pkgPopup.Hide();
	if (m_castPopup.GetSafeHwnd()) m_castPopup.Hide();
	if (target == m_curItem || source == m_curItem)
		m_preview.Clear();
	const CString oldImage = FindImageFor(oldPath);
	const CString prevT = PreviewFileOf(target), prevS = PreviewFileOf(source);
	const CString oldCache = m_lib.CoverCacheFile(oldPath);

	auto shellOp = [this](UINT func, const CString& from, const CString& to, UINT flags) -> bool
	{
		std::vector<wchar_t> f(from.GetString(), from.GetString() + from.GetLength());
		f.push_back(L'\0');
		f.push_back(L'\0');   // 이중 NULL 종료
		std::vector<wchar_t> t(to.GetString(), to.GetString() + to.GetLength());
		t.push_back(L'\0');
		t.push_back(L'\0');
		SHFILEOPSTRUCTW op = {};
		op.hwnd = m_hWnd;
		op.wFunc = func;
		op.pFrom = f.data();
		op.pTo = to.IsEmpty() ? nullptr : t.data();
		op.fFlags = static_cast<FILEOP_FLAGS>(flags);
		return ::SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted;
	};
	// 1) 새 파일 → 대상 폴더의 임시 이름 (다른 드라이브면 복사 - 오래 걸리면 Windows 진행 창)
	if (!inPlace)
	{
		if (!MoveFileWithRetry(srcPath, tmpPath) && ::GetLastError() == ERROR_NOT_SAME_DEVICE)
			shellOp(FO_MOVE, srcPath, tmpPath, FOF_NOCONFIRMATION | FOF_NOERRORUI);   // 다른 드라이브: 복사 후 삭제
		if (::PathIsDirectoryW(tmpPath))
		{
			::RemoveDirectoryW(tmpPath);
			return L"새 파일을 옮기지 못했습니다.\n" + srcPath;
		}
		if (!::PathFileExistsW(tmpPath) || ::PathFileExistsW(srcPath))
		{
			if (::PathFileExistsW(tmpPath) && ::PathFileExistsW(srcPath))
				::DeleteFileW(tmpPath);   // 복사가 중간에 멈춤 → 남은 임시 파일 정리
			return L"새 파일을 옮기지 못했습니다 (사용 중이거나 권한이 없을 수 있음).\n" + srcPath;
		}
	}
	// 2) 원래 파일 → 휴지통
	if (::PathFileExistsW(oldPath))
	{
		shellOp(FO_DELETE, oldPath, CString(), FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI);
		if (::PathFileExistsW(oldPath))
		{
			if (!inPlace)
			{
				if (!MoveFileWithRetry(tmpPath, srcPath) && ::GetLastError() == ERROR_NOT_SAME_DEVICE)
					shellOp(FO_MOVE, tmpPath, srcPath, FOF_NOCONFIRMATION | FOF_NOERRORUI);   // 되돌림
			}
			return L"원래 파일을 휴지통으로 보내지 못했습니다 (사용 중이거나 권한이 없을 수 있음).\n" + oldPath;
		}
	}
	// 3) 임시 이름 → 최종 이름
	if (!inPlace && !MoveFileWithRetry(tmpPath, newPath))
		return L"원래 파일은 휴지통으로 보냈지만 새 파일의 이름을 바꾸지 못했습니다.\n" + tmpPath +
			L"\n\n이 파일의 이름을 직접 바꾸거나, 휴지통에서 원래 파일을 되살리세요.\n" + LastErrorText(::GetLastError());

	// 커버 "영상.mp4.jpg" 형식은 확장자가 바뀌면 이름도 따라감 ("영상.jpg" · "영상_V.jpg" 는 그대로 맞음)
	if (!oldImage.IsEmpty() && newPath.CompareNoCase(oldPath) != 0 && oldImage.GetLength() > oldPath.GetLength() &&
		_wcsnicmp(oldImage, oldPath, oldPath.GetLength()) == 0 && oldImage[oldPath.GetLength()] == L'.')
	{
		const CString newImage = newPath + oldImage.Mid(oldPath.GetLength());
		if (!::PathFileExistsW(newImage))
			MoveFileWithRetry(oldImage, newImage);
	}
	// 이동식 디스크 커버 캐시 (경로로 정해지는 파일)
	const CString newCache = m_lib.CoverCacheFile(newPath);
	if (!oldCache.IsEmpty() && !newCache.IsEmpty() && oldCache.CompareNoCase(newCache) != 0 && ::PathFileExistsW(oldCache))
		::MoveFileExW(oldCache, newCache, MOVEFILE_REPLACE_EXISTING);
	if (!prevT.IsEmpty())
		::DeleteFileW(prevT);
	if (!prevS.IsEmpty())
		::DeleteFileW(prevS);

	// DB
	BeginLibraryChange();
	CString lowOld = oldPath, lowSrc = srcPath, lowNew = newPath;
	lowOld.MakeLower();
	lowSrc.MakeLower();
	lowNew.MakeLower();
	for (const CString& low : { lowOld, lowSrc, lowNew })
	{
		m_cardMedia.erase(low);
		m_cardMediaRequested.erase(low);
	}
	for (const CString& p : { oldPath, srcPath, newPath })
	{
		m_thumbIndex.erase(CVideoLibrary::MakeKey(p));
		m_mediaInfo.Forget(p);
		CMediaInfoLabel::ForgetDisk(p);
	}
	const bool wasChecked = m_videoChecked.erase(lowOld) > 0;
	m_videoChecked.erase(lowSrc);
	if (wasChecked)
		m_videoChecked.insert(lowNew);
	VideoItem& v = m_lib.items[target];
	v.path = newPath;
	WIN32_FILE_ATTRIBUTE_DATA fa = {};
	if (::GetFileAttributesExW(newPath, GetFileExInfoStandard, &fa))
	{
		v.size = (static_cast<ULONGLONG>(fa.nFileSizeHigh) << 32) | fa.nFileSizeLow;
		v.modified = (static_cast<ULONGLONG>(fa.ftLastWriteTime.dwHighDateTime) << 32) | fa.ftLastWriteTime.dwLowDateTime;
	}
	m_lib.items.erase(m_lib.items.begin() + source);
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	ClearVideoCovers();   // 카드 이미지 다시 (경로가 바뀜)
	m_shotThumbs.clear();
	m_shotFiles.clear();
	m_shotVideo.Empty();
	m_catsDirty = true;
	ApplyFilter();
	MarkCategoriesDirty();
	return CString();
}

void CRuliTissueDlg::OnManageCheck()
{
	OpenVideoCheck();
}

void CRuliTissueDlg::OnVideoCheck()
{
	const int idx = GetSelectedItem();
	if (idx < 0)
		return;
	const std::vector<int> parts = SplitPartItems(idx);   // 분할 영상: 모든 파트
	OpenVideoCheck(&parts);
}

void CRuliTissueDlg::OnVideoCheckChecked()
{
	std::vector<int> items;
	for (size_t i = 0; i < m_lib.items.size(); ++i)
		if (IsItemChecked(static_cast<int>(i)))
			items.push_back(static_cast<int>(i));
	OpenVideoCheck(&items);
}

void CRuliTissueDlg::OnManageFiles()
{
	// 파일 관리 창: 등록 폴더 트리 + 규칙(등록 폴더\배우\[YYYY.MM.DD]품번\품번.mp4 · 품번.jpg) 검사 · 복구
	CommitDetails();
	StopPreviewPlayer();   // 옮길 영상의 미리보기를 쥐고 있지 않게
	StopWallPlayers();
	if (m_pkgPopup.GetSafeHwnd()) m_pkgPopup.Hide();
	if (m_castPopup.GetSafeHwnd()) m_castPopup.Hide();
	CFileManageDlg dlg(m_lib, this);
	dlg.m_onPathChanged = [this](const CString& oldPath, const CString& newPath)
	{
		CarryPreviewFiles(oldPath, newPath);   // 미리보기 영상 · 커버 캐시도 새 경로 이름으로
	};
	dlg.m_isBusy = [this](const CString& path) -> bool
	{
		// 스크린샷 추출 · 미리보기 만들기 중이거나 대기 중인 영상은 옮기지 않음
		if (m_shotBusy && m_shotVideoPath.CompareNoCase(path) == 0)
			return true;
		if (ShotQueuePos(path) > 0)
			return true;
		if (m_prevBusy && m_prevBusyPath.CompareNoCase(path) == 0)
			return true;
		for (const PreviewJob& j : m_prevQueue)
			if (j.path.CompareNoCase(path) == 0)
				return true;
		return false;
	};
	dlg.DoModal();
	if (!dlg.m_changed)
		return;
	m_lib.Save();
	ClearVideoCovers();   // 카드 이미지 다시 (경로가 바뀜)
	const int cur = m_curItem;
	ApplyFilter();
	if (cur >= 0 && cur == m_curItem)
		ShowDetails(cur);
	UpdateStatus();
}

void CRuliTissueDlg::OnManageSeries()
{
	// 품번 관리 창: 지금 보고 있는 제작사 / 레이블 (또는 지금 영상의 레이블 · 제작사) 선택
	CString select;
	if (m_mode == MODE_STUDIO && (m_catKind == CAT_VALUE || m_catKind == CAT_LABEL) && !m_drill.IsEmpty())
		select = m_catValue;
	else if (m_mode == MODE_STUDIO && (m_catSelKind == CAT_VALUE || m_catSelKind == CAT_LABEL))
		select = m_catSelValue;
	else if (m_curItem >= 0)
		select = m_lib.items[m_curItem].studio;   // 레이블은 품번 DB 의 칸 (왼쪽 목록은 제작사만)
	CSeriesDlg dlg(m_lib, select, this);
	OpenSeriesManager(dlg);
}

void CRuliTissueDlg::OpenSeriesManager(CSeriesDlg& dlg)
{
	CommitDetails();
	dlg.DoModal();
	if (!dlg.m_changed)
		return;
	m_lib.RefreshDerivedLabels();   // 영상 레이블 = 품번 DB 의 레이블 (바뀐 레이블 반영)
	m_lib.Save();
	if (!IsCategoryListMode() && !IsActorGridMode())
		ApplyFilter();              // 카드 · [레이블] 보기 묶음 다시
	const int cur = m_curItem;
	if (cur >= 0)
		ShowDetails(cur);   // 품번 옆 라벨 · 설명 다시
	if (IsCategoryListMode())
		ShowNamedInfo(m_listCat.GetNextItem(-1, LVNI_SELECTED));
}

void CRuliTissueDlg::OpenListManager(int kind, const CString& selectName)
{
	CommitDetails();

	CNameListDlg dlg(m_lib, kind, selectName, this);
	dlg.m_getLogo = [this](const CString& path) { return GetStudioLogo(path); };   // 상위 · 레이블 칩의 이미지
	dlg.DoModal();
	if (!dlg.m_changed)
		return;

	m_lib.Save();
	const int cur = m_curItem;
	const int mode = (kind == LIST_STUDIO) ? MODE_STUDIO : MODE_TAG;
	if (m_mode == mode && !m_drill.IsEmpty() &&
		((m_catKind == CAT_VALUE && m_lib.FindNamed(kind, m_catValue) < 0) ||
		 (m_catKind == CAT_LABEL && m_lib.FindLabel(m_catValue) < 0)))
	{
		BackToList();   // 보고 있던 항목이 삭제/이름 변경됨
		return;
	}
	RebuildCategories();
	if (IsCategoryListMode())
		ShowNamedInfo(m_listCat.GetNextItem(-1, LVNI_SELECTED));
	ApplyFilter();
	if (cur >= 0 && cur == m_curItem)
		ShowDetails(cur);
	m_list.Invalidate(FALSE);
	m_grid.Invalidate(FALSE);
}

// ---------------------------------------------------------------------------
// 배우 보기: 배우 격자 → (더블클릭) 출연작 → [◀ 배우 목록]

void CRuliTissueDlg::BackToList()
{
	CommitDetails();
	m_drill.Empty();
	m_drillActorIdx = -1;
	LeaveActorDrillFilters();   // 영상 탭 정렬 · 별점 · 페이지당 개수로 되돌림
	if (m_mode == MODE_ACTOR || m_mode == MODE_STUDIO)
	{
		// 확대 단계: 배우 격자 / 제작사 목록 값으로
		m_zoomSlider.SetPos(m_zoom[ZoomSlot()]);
		SetupActorCards();
	}
	m_catKind = CAT_ALL;
	m_catValue.Empty();

	ShowDetails(-1);
	UpdateLeftPane();
	m_editSearch.SetWindowText(m_savedSearch);   // EN_CHANGE → 목록 갱신
	RebuildCategories();                          // 배우: 배우 격자 / 스튜디오·태그: 목록
	ApplyFilter();
	if (m_mode == MODE_ACTOR)
	{
		m_actorGrid.SetFocus();
		ShowActorInfo(SelectedActorIndex());
	}
	else
	{
		if (CatGridActive() && !StudioListView()) m_catGrid.SetFocus(); else m_listCat.SetFocus();
		ShowNamedInfo(m_listCat.GetNextItem(-1, LVNI_SELECTED));
	}
}

// --- 배우 격자 데이터 제공 ---

// ---------------------------------------------------------------------------
// 배우 카드

// --- 영상 카드 체크 ---

bool CRuliTissueDlg::IsItemChecked(int idx) const
{
	if (m_videoChecked.empty() || idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
		return false;
	CString key = m_lib.items[idx].path;
	key.MakeLower();
	return m_videoChecked.count(key) > 0;
}

int CRuliTissueDlg::CheckedItemCount() const
{
	int n = 0;
	for (size_t i = 0; i < m_lib.items.size() && !m_videoChecked.empty(); ++i)
		if (IsItemChecked(static_cast<int>(i)))
			++n;
	return n;
}

bool CRuliTissueDlg::IsVideoCardChecked(int g) const
{
	const int row = GridRowOf(g);
	return row >= 0 && row < static_cast<int>(m_view.size()) && IsItemChecked(m_view[row]);
}

void CRuliTissueDlg::ToggleVideoCheck(int g)
{
	const int row = GridRowOf(g);
	if (row < 0 || row >= static_cast<int>(m_view.size()))
		return;
	const bool on = !IsVideoCardChecked(g);
	// 분할 영상 합쳐 보기 카드: 파트 모두 같이
	std::vector<int> rows;
	auto pit = m_gridParts.find(g);
	if (pit != m_gridParts.end())
		rows = pit->second;
	else
		rows.push_back(row);
	for (int r : rows)
	{
		if (r < 0 || r >= static_cast<int>(m_view.size()))
			continue;
		CString key = m_lib.items[m_view[r]].path;
		key.MakeLower();
		if (on)
			m_videoChecked.insert(key);
		else
			m_videoChecked.erase(key);
	}
	CRect tile;
	if (m_grid.GetTileRect(g, tile))
		m_grid.InvalidateRect(&tile, FALSE);
}

void CRuliTissueDlg::OnVideoDeleteChecked()
{
	// 체크한 영상의 DB 정보를 모두 삭제 (파일은 그대로) - 하나 삭제([DB에서 삭제])와 같은 규칙
	//  저장된 영상(파일 있음) → 임시 항목으로 되돌림, 임시 항목 · 파일 없는 영상 → 목록에서 빠짐
	std::vector<int> list;
	for (size_t i = 0; i < m_lib.items.size() && !m_videoChecked.empty(); ++i)
		if (IsItemChecked(static_cast<int>(i)))
			list.push_back(static_cast<int>(i));
	if (list.empty())
	{
		m_videoChecked.clear();
		return;
	}
	CString msg;
	msg.Format(L"체크한 영상 %d개의 DB 정보를 삭제할까요?\n(파일은 삭제되지 않습니다 - 파일이 있으면 임시 항목으로 돌아가고, 임시 항목 · 파일이 없는 영상은 목록에서 빠집니다)\n\n",
		static_cast<int>(list.size()));
	for (size_t k = 0; k < list.size() && k < 15; ++k)
	{
		const VideoItem& v = m_lib.items[list[k]];
		msg += L"  " + (v.title.IsEmpty() ? v.FileName() : v.title) + L"\n";
	}
	if (list.size() > 15)
	{
		CString more;
		more.Format(L"  … 외 %d개\n", static_cast<int>(list.size() - 15));
		msg += more;
	}
	if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
		return;

	CommitDetails();
	const int row = GetSelectedRow();
	BeginLibraryChange();
	for (auto it = list.rbegin(); it != list.rend(); ++it)   // 뒤에서부터 (지워도 앞 번호 그대로)
	{
		const int idx = *it;
		const VideoItem old = m_lib.items[idx];
		const bool exists = ::PathFileExistsW(old.path) != FALSE;
		if (!old.pending && exists)
		{
			VideoItem fresh;
			fresh.path = old.path;
			fresh.size = old.size;
			fresh.modified = old.modified;
			fresh.prevKey = old.prevKey;   // 같은 파일 → 미리보기는 그대로
			fresh.pending = true;
			m_lib.ApplyFolderStructure(fresh);   // 폴더 구조/이름의 배우·스튜디오·발매일은 다시 자동 지정
			m_lib.items[idx] = fresh;
		}
		else
			m_lib.items.erase(m_lib.items.begin() + idx);
	}
	m_videoChecked.clear();
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	m_catsDirty = true;
	ApplyFilter();
	if (!m_view.empty())
	{
		const int next = (std::min)((std::max)(row, 0), static_cast<int>(m_view.size()) - 1);
		m_list.SetItemState(next, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
		m_list.EnsureVisible(next, FALSE);
	}
	else
	{
		CommitDetails();
		ShowDetails(-1);
	}
}

int CRuliTissueDlg::CheckAllCount() const
{
	if (IsActorGridMode())
		return static_cast<int>(m_actorRows.size());
	if (CatChecksEnabled())
	{
		int n = 0;
		for (const CatRow& r : m_catRows)
			if (r.kind == CAT_VALUE || r.kind == CAT_LABEL)
				++n;
		return n;
	}
	if (IsCategoryListMode() || YearViewActive())
		return 0;   // 제작사 [리스트] 보기 · 연도별 보기: 체크 칸 없음
	return static_cast<int>(m_view.size());   // 영상 격자: 지금 페이지
}

void CRuliTissueDlg::OnCheckAll()
{
	if (IsActorGridMode())
	{
		for (int idx : m_actorRows)
		{
			if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
				continue;
			CString key = m_lib.actors[idx].name;
			key.MakeLower();
			m_actorChecked.insert(key);
		}
		m_actorGrid.Invalidate(FALSE);
		return;
	}
	if (CatChecksEnabled())
	{
		for (const CatRow& r : m_catRows)
			if (r.kind == CAT_VALUE || r.kind == CAT_LABEL)
				m_catChecked[m_mode].insert(CatCheckKey(r.kind, r.value));
		m_catGrid.Invalidate(FALSE);
		if (m_studioTree.GetSafeHwnd())
			m_studioTree.Invalidate(FALSE);   // 제작사 [계층] 보기 노드 체크 칸
		return;
	}
	if (IsCategoryListMode() || YearViewActive())
		return;
	for (int idx : m_view)   // 지금 페이지의 영상 (합쳐 보기 카드의 파트도 m_view 에 모두 있음)
	{
		if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
			continue;
		CString key = m_lib.items[idx].path;
		key.MakeLower();
		m_videoChecked.insert(key);
	}
	m_grid.Invalidate(FALSE);
	if (m_list.GetSafeHwnd())
		m_list.Invalidate(FALSE);   // [리스트] 체크 칸
}

void CRuliTissueDlg::OnVideoUncheckAll()
{
	m_videoChecked.clear();
	if (m_grid.GetSafeHwnd())
		m_grid.Invalidate(FALSE);
	if (m_list.GetSafeHwnd())
		m_list.Invalidate(FALSE);   // [리스트] 체크 칸
}

// ---------------------------------------------------------------------------
// 텍스트로 정보 입력 (정보 txt 와 같은 "항목: 값" 규칙)

int CRuliTissueDlg::VideoColumns(int step, bool wall, int monitorW) const
{
	// 영상 화면 확대 단계(1 ~ 4)별 가로 칸 수 - 상세 화면을 접었을 때의 격자 폭(창 최대화) 기준
	//  해상도(모니터 가로 픽셀)별로 따로 정함. 아직 2K(2560) 만 맞춤 - 다른 해상도는 2K 값을 그대로 씀 (나중에 맞출 자리)
	struct Row { int maxW; int grid[4]; int wall[4]; };
	static const Row table[] = {
		{ 1920, { 9, 8, 6, 4 }, { 8, 6, 5, 3 } },   // FHD 이하 (임시: 2K 와 같음)
		{ 2560, { 9, 8, 6, 4 }, { 8, 6, 5, 3 } },   // 2K (2560 x 1440) - 격자 9 / 8 / 6 / 4, 월 모드 8 / 6 / 5 / 3
		{ 99999, { 9, 8, 6, 4 }, { 8, 6, 5, 3 } },  // 4K 등 (임시: 2K 와 같음)
	};
	step = (std::max)(0, (std::min)(3, step));
	for (const Row& r : table)
		if (monitorW <= r.maxW)
			return wall ? r.wall[step] : r.grid[step];
	return wall ? table[1].wall[step] : table[1].grid[step];
}

int CRuliTissueDlg::VideoRefGridWidth(int* monitorW)
{
	// 창이 놓인 모니터의 작업 영역 폭 = 최대화했을 때의 창 안쪽 폭 → 상세 화면 접힘일 때 격자 폭 (여백 · 접기 바 · 격자 테두리 · 스크롤바 뺌)
	//  처음 한 번(프로그램을 켤 때의 모니터)만 계산해 두고 그대로 씀 - 창을 다른 모니터로 옮겨도 다시 계산하지 않음
	if (m_lastRefGridW > 0)
	{
		if (monitorW)
			*monitorW = m_refMonitorW;
		return m_lastRefGridW;
	}
	HMONITOR mon = ::MonitorFromWindow(GetSafeHwnd(), MONITOR_DEFAULTTONEAREST);
	MONITORINFO mi = { sizeof(mi) };
	if (!::GetMonitorInfoW(mon, &mi))
		return 0;
	m_refMonitorW = mi.rcMonitor.right - mi.rcMonitor.left;
	if (monitorW)
		*monitorW = m_refMonitorW;
	const int clientW = mi.rcWork.right - mi.rcWork.left;
	const int m = DX(6);
	int gridOuter = clientW - 2 * m - DetailBarW();
	// 격자 창의 바깥 - 안쪽 차이 (테두리 + 세로 스크롤바)
	int nonClient = ::GetSystemMetrics(SM_CXEDGE) * 2 + ::GetSystemMetrics(SM_CXVSCROLL);
	if (m_grid.GetSafeHwnd())
	{
		CRect wr, cr;
		m_grid.GetWindowRect(&wr);
		m_grid.GetClientRect(&cr);
		if (wr.Width() > 0 && wr.Width() > cr.Width())
			nonClient = (std::max)(nonClient, wr.Width() - cr.Width());
	}
	m_lastRefGridW = gridOuter - nonClient - 2;   // 반올림 오차로 한 칸이 밀리지 않게 조금 여유
	return m_lastRefGridW;
}

double CRuliTissueDlg::ZoomFactor() const
{
	static const double kZoom[4] = { 1.0, 1.3, 1.65, 2.1 };
	return kZoom[(std::max)(0, (std::min)(3, m_zoom[ZoomSlot()]))];   // 배우 출연작 화면은 따로
}

void CRuliTissueDlg::OnZoomChanged(int pos)
{
	if (m_mode < MODE_VIDEO || m_mode >= MODE_COUNT)
		return;
	const int slot = ZoomSlot();   // 배우 탭: 배우 격자(1) / 출연작 화면(4) 따로 저장
	m_zoom[slot] = pos;
	CString keyName;
	keyName.Format(L"Zoom%d", slot);
	AfxGetApp()->WriteProfileInt(L"Settings", keyName, pos);

	CWaitCursor wait;
	SetupActorCards();   // 현재 탭 확대 단계로 카드 크기 다시 계산 (이미지도 새 크기로 다시 읽음)
	// 배율을 바꾸면 스크롤은 맨 처음으로 (고른 카드로 옮기지 않음)
	for (CVideoGrid* g : { &m_grid, &m_actorGrid, &m_catGrid })
		if (g->GetSafeHwnd())
		{
			g->ScrollToTop();
			g->Invalidate(FALSE);
		}
}

// ---------------------------------------------------------------------------
// [레이블] 보기 (제작사 · 레이블 영상 화면): 레이블 + 품번 접두어 묶음마다 머리줄, 줄마다 체크 · 품번 · 세로 커버 · 제목 · 출연 배우 · 발매일

void CRuliTissueDlg::LabelGroupKey(int itemIdx, CString& label, CString& code) const
{
	label.Empty();
	code.Empty();
	if (itemIdx < 0 || itemIdx >= static_cast<int>(m_lib.items.size()))
		return;
	// 묶음 = 품번 DB 의 레이블 + 품번 접두어 - 둘 다 영상의 품번에서 구함 (저장 영상 · 임시 영상 모두 같은 규칙)
	//  예전: 영상의 시리즈 칸(여러 접두어를 가진 항목은 "SONE, SSIS" 처럼 항목 이름 전체)을 먼저 써서,
	//        시리즈 칸이 채워진 저장 영상과 비어 있는 임시 영상이 같은 품번인데 다른 묶음으로 나뉘었음
	const CString effCode = LabelViewCode(itemIdx);
	SeriesInfo si;
	bool amb = false;
	if (m_lib.SeriesInfoForCode(effCode, si, m_lib.items[itemIdx].studio, &amb))
		label = si.label.Trim();
	else if (amb)
		label = L"(품번 중복 \x00B7 제작사 필요)";   // 같은 접두어가 여러 제작사에 있는데 영상 제작사로 고르지 못함
	code = CVideoLibrary::CodePrefixOf(effCode);
}

CString CRuliTissueDlg::LabelViewCode(int itemIdx) const
{
	// [레이블] 보기용 품번: 영상 품번 (비어 있으면 파일 · 폴더 이름에서 - 아직 품번을 채우지 않은 임시 영상)
	if (itemIdx < 0 || itemIdx >= static_cast<int>(m_lib.items.size()))
		return CString();
	const VideoItem& v = m_lib.items[itemIdx];
	CString c = v.code;
	c.Trim();
	if (!c.IsEmpty())
		return c;
	CString stem = v.FileName();
	::PathRemoveExtensionW(stem.GetBuffer());
	stem.ReleaseBuffer();
	c = CVideoLibrary::ExtractCode(stem);
	if (c.IsEmpty())
	{
		CString folder = v.path.Left(static_cast<int>(::PathFindFileNameW(v.path) - static_cast<LPCWSTR>(v.path)));
		folder.TrimRight(L"\\");
		c = CVideoLibrary::ExtractCode(::PathFindFileNameW(folder));
	}
	return c;
}

void CRuliTissueDlg::GroupViewByLabel()
{
	// 정렬 고정 (정렬 콤보는 숨김): 품번 DB 의 레이블 순번 (제작사 → 품번 관리 창의 순서 → 항목 안 접두어 순서)
	//  품번 DB 에 없는 품번은 맨 뒤 (레이블 이름 → 접두어 순), 묶음 안은 품번 순
	struct Key { bool reg = false; int owner = 0, index = 0, part = 0, sub = -1; CString label, prefix, code; };   // sub: 복합 레이블 번호 (싱글 -1, 맞는 번호 없음 -2)
	std::map<int, Key> keys;
	for (int i : m_view)
	{
		Key k;
		LabelGroupKey(i, k.label, k.prefix);
		k.code = LabelViewCode(i);   // 임시 영상 (품번 칸이 빈 경우)도 파일 이름의 품번으로
		k.reg = m_lib.SeriesSlotForCode(k.code, k.owner, k.index, k.part, &k.sub, m_lib.items[i].studio);
		keys[i] = k;
	}
	std::stable_sort(m_view.begin(), m_view.end(), [&keys](int a, int b)
	{
		const Key& ka = keys[a];
		const Key& kb = keys[b];
		if (ka.reg != kb.reg)
			return ka.reg;
		if (ka.reg)
		{
			if (ka.owner != kb.owner) return ka.owner < kb.owner;
			if (ka.index != kb.index) return ka.index < kb.index;
			if (ka.sub != kb.sub)     // 복합 레이블: 레이블 순서대로, 맞는 번호가 없는 품번(레이블 없음)은 그 항목 맨 뒤
				return (ka.sub == -2 ? INT_MAX : ka.sub) < (kb.sub == -2 ? INT_MAX : kb.sub);
			if (ka.part != kb.part)   return ka.part < kb.part;
		}
		else
		{
			if (ka.label.IsEmpty() != kb.label.IsEmpty())
				return !ka.label.IsEmpty();
			const int lc = ::StrCmpLogicalW(ka.label, kb.label);
			if (lc != 0)
				return lc < 0;
			if (ka.prefix.IsEmpty() != kb.prefix.IsEmpty())
				return !ka.prefix.IsEmpty();
			const int pc = ::StrCmpLogicalW(ka.prefix, kb.prefix);
			if (pc != 0)
				return pc < 0;
		}
		return ::StrCmpLogicalW(ka.code, kb.code) < 0;   // 묶음 안: 품번 순
	});
}

void CRuliTissueDlg::UpdateLabelLines()
{
	m_labelGroups.clear();
	if (!VideoLabelActive() || !m_grid.GetSafeHwnd())
	{
		m_grid.SetLines({});
		return;
	}
	// 카드마다 한 줄, 묶음이 바뀌는 카드 위에 머리줄
	//  묶음 = 품번 DB 의 레이블 항목 하나 (품번 접두어가 여러 개여도 한 묶음, 머리줄에 "SONE, SSIS" 처럼 모두)
	//  품번 DB 에 없는 품번은 레이블 이름 + 접두어마다
	std::vector<GridLine> lines;
	const int count = GridGetCount();
	CString prevKey;
	int groupStart = -1;
	for (int g = 0; g < count; ++g)
	{
		const int row = GridRowOf(g);
		CString l, c, key;
		bool reg = false;
		if (row >= 0 && row < static_cast<int>(m_view.size()))
		{
			LabelGroupKey(m_view[row], l, c);
			int o = -1, ix = -1, pt = -1, sb = -1;
			reg = m_lib.SeriesSlotForCode(LabelViewCode(m_view[row]), o, ix, pt, &sb, m_lib.items[m_view[row]].studio);
			if (reg)
				key.Format(L"R|%d|%d|%d", o, ix, sb);   // 복합 레이블은 레이블마다 따로 묶음
			else
			{
				CString ll = l, cc = c;
				ll.MakeLower();
				cc.MakeUpper();
				key = L"U|" + ll + L"|" + cc;
			}
		}
		const bool head = (g == 0) || key != prevKey;
		if (head)
		{
			groupStart = g;
			LabelGroup grp;
			grp.label = l;
			grp.code = c;
			SeriesInfo si;   // 품번(시리즈)의 레이블 · 설명 · 대표 이미지 · 품번 접두어들
			if (row >= 0 && row < static_cast<int>(m_view.size()) && m_lib.SeriesInfoForCode(LabelViewCode(m_view[row]), si, m_lib.items[m_view[row]].studio))
			{
				if (reg)
				{
					CString codes;   // 그 레이블 항목의 품번 접두어 모두
					for (CString p : CVideoLibrary::SplitList(si.name))
					{
						p.Trim();
						if (p.IsEmpty()) continue;
						if (!codes.IsEmpty()) codes += L", ";
						codes += p;
					}
					if (!codes.IsEmpty())
						grp.code = codes;
				}
				grp.seriesLabel = si.label;
				grp.seriesLabel.Trim();
				grp.desc = si.desc;
				grp.desc.Replace(L"\r\n", L" ");
				grp.desc.Replace(L'\n', L' ');
				grp.desc.Trim();
				grp.image = si.image;
			}
			if (grp.image.IsEmpty())
				grp.image = m_lib.LabelImage(!grp.seriesLabel.IsEmpty() ? grp.seriesLabel : grp.label);   // 같은 레이블의 다른 품번 이미지
			if (!grp.image.IsEmpty() && ::GetFileAttributesW(grp.image) == INVALID_FILE_ATTRIBUTES)
				grp.image.Empty();
			m_labelGroups[g] = grp;
			prevKey = key;
		}
		++m_labelGroups[groupStart].count;
		if (head)
		{
			// 묶음마다 줄 하나 (격자가 카드를 2열 · 1열로 나눠 넘김)
			GridLine ln;
			ln.start = g;
			ln.header = true;
			if (!m_labelGroups[g].image.IsEmpty())
				ln.headerH = m_lgroupH + m_limgH + DX(6);   // 레이블 이미지 줄만큼 높게
			lines.push_back(ln);
		}
	}
	m_grid.SetLines(lines);
}

CRuliTissueDlg::LabelCols CRuliTissueDlg::LabelColumns(const CRect& card)
{
	// 왼쪽부터 체크 · 세로 커버 (고정 폭) · 정보 (품번 / 발매일 / 제목 줄마다, 남는 폭) · 출연 배우 (오른쪽, 폭의 38%)
	LabelCols c;
	const int pad = DX(8);
	const int cy = (card.top + card.bottom) / 2;
	int x = card.left + pad;
	c.check = CRect(x, cy - m_checkSize / 2, x + m_checkSize, cy - m_checkSize / 2 + m_checkSize);
	x = c.check.right + pad;
	c.cover = CRect(x, cy - m_lrowCoverH / 2, x + m_lrowCoverW, cy - m_lrowCoverH / 2 + m_lrowCoverH);
	x = c.cover.right + pad + DX(2);
	const int right = card.right - pad;
	const int avail = (std::max)(0, right - x);
	const int actorsW = (std::max)((std::min)(DX(90), avail / 2), (std::min)(DX(170), avail * 38 / 100));
	c.info = CRect(x, card.top + DX(5), (std::max)(x, right - actorsW - pad), card.bottom - DX(5));
	c.actors = CRect(c.info.right + pad, card.top + DX(4), right, card.bottom - DX(4));
	int y = c.info.top;
	c.code = CRect(c.info.left, y, c.info.right, y + m_lcodeLineH);
	y = c.code.bottom + DX(1);
	c.release = CRect(c.info.left, y, c.info.right, y + m_llineH + DX(4));   // "● 임시" 처럼 다른 글꼴로 그려지는 기호도 위아래가 잘리지 않게 여유
	y = c.release.bottom + DX(3);
	c.title = CRect(c.info.left, y, c.info.right, (std::max)(y, static_cast<int>(c.info.bottom)));
	return c;
}

bool CRuliTissueDlg::PkgAnchorRect(int g, CRect& rc)
{
	if (!m_grid.GetCardRect(g, rc))
		return false;
	if (VideoLabelActive())
		rc = LabelColumns(rc).cover;   // [레이블]: 커버 칸에 마우스 → 팝업 (커버 가운데)
	return true;
}

std::vector<CRuliTissueDlg::LabelChip> CRuliTissueDlg::LabelActorChips(int row, const CRect& area)
{
	std::vector<LabelChip> out;
	if (row < 0 || row >= static_cast<int>(m_view.size()) || area.IsRectEmpty())
		return out;
	const VideoItem& v = m_lib.items[m_view[row]];
	std::vector<CString> names;
	for (CString n : CVideoLibrary::SplitList(v.actors))
	{
		n.Trim();
		if (!n.IsEmpty())
			names.push_back(n);
	}
	if (names.empty())
		return out;
	CClientDC cdc(&m_grid);
	CFont* of = cdc.SelectObject(&m_listFont);   // 배우 칩은 [리스트] 글꼴 그대로 (데이터 칸 글자만 1pt 크게)
	const int lh = cdc.GetTextExtent(L"가A").cy;
	const int chipH = lh + 6, gap = 3, padL = 8, padR = 8;
	const int maxLines = (std::max)(1, (static_cast<int>(area.Height()) + gap) / (chipH + gap));
	const int n = static_cast<int>(names.size());
	const int shown = (n <= maxLines) ? n : (std::max)(0, maxLines - 1);   // 넘치면 마지막 줄 "+N"
	const int lines = shown + ((shown < n) ? 1 : 0);
	int y = area.top + (static_cast<int>(area.Height()) - (lines * chipH + (lines - 1) * gap)) / 2;
	const std::vector<CString> credited = CVideoLibrary::SplitList(v.actorAliases);
	for (int i = 0; i < shown; ++i)
	{
		LabelChip c;
		c.tag = names[i];
		c.actor = m_lib.FindActorByAnyName(names[i]);
		c.text = names[i];
		if (c.actor >= 0)
			for (const CString& al : credited)   // 이 작품에서 쓴 별칭이 있으면 그 이름
				if (m_lib.FindActorByAnyName(al) == c.actor)
					c.text = al;
		const int iw = m_actorChips.m_iconWidth ? m_actorChips.m_iconWidth(c.tag, chipH - 4) : 0;
		const int w = padL + (iw > 0 ? iw + 1 : 0) + TextFB::Width(&cdc, c.text) + padR;
		c.rc = CRect(area.left, y, area.left + (std::min)(w, static_cast<int>(area.Width())), y + chipH);
		out.push_back(c);
		y += chipH + gap;
	}
	if (shown < n)
	{
		LabelChip c;
		c.text.Format(L"+%d", n - shown);
		const int w = padL + TextFB::Width(&cdc, c.text) + padR;
		c.rc = CRect(area.left, y, area.left + (std::min)(w, static_cast<int>(area.Width())), y + chipH);
		out.push_back(c);
	}
	cdc.SelectObject(of);
	return out;
}

void CRuliTissueDlg::CheckLabelActorHover()
{
	// [레이블] 보기: 출연 배우 칩에 마우스 → 그 배우 카드 팝업 (영상 상세 배우 칩과 같은 팝업), 벗어나면 닫음
	GUITHREADINFO gti = { sizeof(gti) };
	const bool inMenu = ::GetGUIThreadInfo(::GetCurrentThreadId(), &gti) && (gti.flags & (GUI_INMENUMODE | GUI_POPUPMENUMODE));
	const bool ok = VideoLabelActive() && m_grid.GetSafeHwnd() && m_grid.IsWindowVisible() && ::GetForegroundWindow() == GetSafeHwnd() && !inMenu;
	const int g = ok ? m_grid.HotRow() : -1;
	const int part = ok ? m_grid.HotPart() : 0;
	if (g >= 0 && part >= kLabelActorPart && part < kVideoCheckPart * 10)
	{
		CRect card;
		if (m_grid.GetCardRect(g, card))
		{
			const std::vector<LabelChip> chips = LabelActorChips(GridRowOf(g), LabelColumns(card).actors);
			const int i = part - kLabelActorPart;
			if (i >= 0 && i < static_cast<int>(chips.size()) && chips[i].actor >= 0)
			{
				CRect scr = chips[i].rc;
				m_grid.ClientToScreen(&scr);
				if (chips[i].actor != m_actorPopupIdx)
				{
					m_actorPopupIdx = chips[i].actor;
					m_actorPopup.Invalidate(FALSE);
				}
				if (!m_labelActorPopupOn || scr != m_labelChipScreen || !m_actorPopup.IsWindowVisible())
				{
					m_labelChipScreen = scr;
					m_actorPopup.ShowNear(scr, CSize(m_cardW + 2, m_cardH - ActorCardCountsH() + 2));   // 영상 상세 배우 칩과 같은 크기
				}
				m_labelActorPopupOn = true;
				return;
			}
		}
	}
	if (m_labelActorPopupOn)
	{
		m_actorPopup.Hide();
		m_labelActorPopupOn = false;
	}
}

void CRuliTissueDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == kDeferSaveTimer)
	{
		FlushDeferredSave();   // 별점 · 검열 바꾼 뒤 1초: 디스크 저장
		return;
	}
	if (nIDEvent == kListMediaTimer)
	{
		KillTimer(kListMediaTimer);
		m_listMediaTimer = false;
		if (VideoListActive() && m_list.GetSafeHwnd())
			m_list.Invalidate(FALSE);
		return;
	}
	if (nIDEvent == kLoadAnimTimer)
	{
		// 이미지 불러오는 중 표시 움직임: 지난번 이후 "읽는 중"으로 그린 영상 자리만 다시 그림 (다 읽었거나 안 보이면 다음엔 안 적혀 멈춤)
		std::set<int> items;
		items.swap(m_loadAnimItems);
		const bool pkg = m_loadAnimPkg;
		m_loadAnimPkg = false;
		if (items.empty() && !pkg)
		{
			KillTimer(kLoadAnimTimer);
			m_loadAnimOn = false;
			return;
		}
		for (int item : items)
			InvalidateCoverItem(item);
		if (pkg && m_pkgPopup.GetSafeHwnd() && m_pkgPopup.IsWindowVisible())
			m_pkgPopup.Invalidate(FALSE);
		return;
	}
	if (nIDEvent == kGearSpinTimer)
	{
		// 미리보기를 만드는 동안 설정 버튼 톱니바퀴를 돌림
		m_gearAngle += 9.0;
		if (m_gearAngle >= 360.0)
			m_gearAngle -= 360.0;
		if (m_btnSettings.GetSafeHwnd())
			m_btnSettings.SetIconAngle(m_gearAngle);
		return;
	}
	if (nIDEvent == kPreviewHoverTimer)
	{
		// [월 모드] 재생 / 일시정지: 프로그램이 앞에 있고 스크롤이 0.3초 멈췄을 때만 재생
		if (VideoWallActive())
		{
			const bool play = WallShouldPlay();
			if (play != m_wallPlaying)
			{
				ApplyWallPlayState(play);
				if (play)
					SyncWallPlayers();   // 멈춘 동안 새로 보인 칸 재생 시작
			}
		}
		// [월 모드] 재생 창: 0.5초마다 (새로 만든 미리보기 · 목록 바뀜 · 창 크기) + 고른 칸이 바뀌면 바로 다시 맞춤
		const int sel = VideoWallActive() ? GridGetSel() : -1;
		if (++m_wallSyncTick >= 8 || sel != m_wallSelItem || (!VideoWallActive() && (!m_wallPlayers.empty() || m_wallRendererTiles)))
		{
			m_wallSyncTick = 0;
			SyncWallPlayers();
		}
		if (VideoWallActive() && m_wallOverlay.GetSafeHwnd())
		{
			// 분할 영상 파트 칸 표시: 마우스가 올라간 칸 · 파트 · 고른 파트가 바뀌면 글자 창 다시 그림
			const size_t hotSig = (static_cast<size_t>(m_grid.HotRow() + 1) * 1000003u) ^ (static_cast<size_t>(m_grid.HotZone()) * 7919u)
				^ (static_cast<size_t>(m_grid.HotPart() + 1) * 104729u) ^ (static_cast<size_t>(GetSelectedRow() + 1) * 31u);
			if (hotSig != m_wallHotSig)
			{
				m_wallHotSig = hotSig;
				m_wallOverlay.Invalidate(FALSE);
			}
		}
		if (m_wallSyncTick != 0 && VideoWallActive() && m_wallOverlay.GetSafeHwnd())
		{
			// 주 창을 옮기거나 크기를 바꾸면 글자 창도 따라감 (자리가 같으면 아무것도 안 함)
			CRect want, cur;
			if (m_grid.GetSafeHwnd() && m_grid.IsWindowVisible() && !IsIconic())
			{
				m_grid.GetClientRect(&want);
				m_grid.ClientToScreen(&want);
				m_wallOverlay.GetWindowRect(&cur);
				if (want != cur || !m_wallOverlay.IsWindowVisible())
					UpdateWallOverlay();
			}
			else
				m_wallOverlay.HideOverlay();
		}
		CheckPackageHover();   // [패키지] 카드 마우스 오버 → [격자] 영상 카드 팝업 (미리보기보다 먼저)
		CheckLabelActorHover();   // [레이블] 출연 배우 칩 마우스 오버 → 배우 카드 팝업
		CheckPkgPreview();     // [패키지] 팝업 카드 커버 → 미리보기 + 분할 영상 파트 칸
		CheckPreviewHover();   // 영상 카드 마우스 오버 → 바로 미리보기 팝업
		UpdateGridPartOverlay();   // 분할 영상 미리보기 위 파트 칸
		CheckCastHover();      // 영상 카드 아래 배우 수 마우스 오버 → 출연 배우 카드 팝업
		CheckCountHover();     // 모든 카드 아래 집계 줄: 마우스 오버 배경
		return;
	}
	if (nIDEvent != kOverlayFadeTimer)
	{
		CDialogEx::OnTimer(nIDEvent);
		return;
	}
	// 영상 카드 덧그림 페이드: 목표(이미지 위 = 0, 아니면 255)까지 한 번에 조금씩 (약 0.12초)
	const int step = 36;
	for (auto it = m_overlayFade.begin(); it != m_overlayFade.end(); )
	{
		const int row = it->first;
		const bool hidden = (m_grid.HotRow() == row && m_grid.HotZone() == 1);
		const int target = hidden ? 0 : 255;
		int& a = it->second;
		a = (a < target) ? (std::min)(target, a + step) : (std::max)(target, a - step);
		CRect r;
		if (m_grid.GetSafeHwnd() && m_grid.GetTileRect(row, r))
			m_grid.InvalidateRect(&r, FALSE);
		if (a == 255 && !hidden)
			it = m_overlayFade.erase(it);   // 다 나타남 → 추적 끝
		else
			++it;
	}
	// 숨긴 채 멈춘 카드만 남으면 타이머는 쉼 (다시 바뀌면 그릴 때 다시 시작)
	bool moving = false;
	for (const auto& kv : m_overlayFade)
	{
		const bool hidden = (m_grid.HotRow() == kv.first && m_grid.HotZone() == 1);
		if (kv.second != (hidden ? 0 : 255)) { moving = true; break; }
	}
	if (!moving && m_fadeTimer)
	{
		KillTimer(kOverlayFadeTimer);
		m_fadeTimer = 0;
	}
}

CString CRuliTissueDlg::GridTipText(int g, const CRect& card, CPoint pt)
{
	const int row = GridRowOf(g);   // 격자 칸 → 행 (합쳐 보기면 카드의 첫 파트)
	{
		CRect badge;
		int pos = 0;
		if (ShotBadgeRect(row, card, badge, nullptr, &pos) && badge.PtInRect(pt))
		{
			if (pos > 0)
				return L"스크린샷 추출 대기 중 - 더블클릭하면 대기열에서 뺌";
			return m_shotCancel ? CString(L"스크린샷 추출을 멈추는 중...") : CString(L"스크린샷 추출 중 - 더블클릭하면 멈춤 (다음 대기 영상으로)");
		}
	}
	// 영상 카드의 제목 3줄 칸 위에서, 제목이 다 보이지 않으면(3줄을 넘어 "…") 제목 전체를 풍선 도움말로
	if (row < 0 || row >= static_cast<int>(m_view.size()))
		return CString();
	if (VideoLabelActive())
	{
		// [레이블]: 제목 · 출연 배우 칸 위 = 그 글자 전체 (잘렸을 수 있으므로)
		const LabelCols cols = LabelColumns(card);
		const VideoItem& lv = m_lib.items[m_view[row]];
		if (cols.title.PtInRect(pt))
			return lv.title.IsEmpty() ? lv.FileName() : lv.title;
		return CString();   // 출연 배우 칸: 칩에 마우스 → 배우 카드 팝업
	}
	const VideoItem& v = m_lib.items[m_view[row]];
	CString rest = v.title;
	rest.Replace(L"\r\n", L" ");
	rest.Replace(L'\n', L' ');
	rest.Trim();
	if (rest.IsEmpty())
		return CString();
	// DrawVideoCard 와 같은 배치: 이미지 → 품번 줄 → 발매일 줄 → 제목 3줄
	const int x = card.left + m_cardPad;
	const int right = card.right - m_cardPad;
	const int top = card.top + m_vcardImgH + m_cardPad + m_videoLineB + DX(2) + m_vcardSubLine + m_vcardMemoGap;
	const CRect titleRc(x, top, right, top + m_vcardSubLine * 3);
	if (!titleRc.PtInRect(pt))
		return CString();
	const int lineW = right - x;
	CString lkey;
	lkey.Format(L"%d|%d|", lineW, m_vcardSubLine);
	lkey += rest;
	auto it = m_titleLines.find(lkey);
	if (it == m_titleLines.end() || it->second.empty())
		return CString();
	const std::vector<CString>& lines = it->second;
	if (lines.size() < 3)
		return CString();   // 3줄 안에 다 들어감
	CClientDC cdc(this);
	CFont* old = cdc.SelectObject(&m_vcardSubFont);
	const bool cut = TextFB::Width(&cdc, lines.back()) > lineW;   // 마지막 줄이 넘치면 "…" 로 잘림
	cdc.SelectObject(old);
	return cut ? rest : CString();
}

bool CRuliTissueDlg::ShotBadgeRect(int row, const CRect& card, CRect& out, CString* text, int* queuePos)
{
	if (!m_shotBusy || row < 0 || row >= static_cast<int>(m_view.size()))
		return false;
	// 분할 영상 합쳐 보기(격자): 카드의 파트 중 하나라도 추출 중 / 대기 중이면 표시
	std::vector<int> rows{ row };
	if (!m_cardImageOnly || VideoImageCardActive())   // 연도별 보기는 묶음 없음 ([세로] 격자 · [월 모드]는 묶음 카드)
	{
		auto pit = m_gridParts.find(GridIdxOf(row));
		if (pit != m_gridParts.end() && GridRowOf(pit->first) == row)
			rows = pit->second;
	}
	CString t;
	int pos = 0;
	bool found = false;
	for (int pr : rows)
	{
		const VideoItem& v = m_lib.items[m_view[pr]];
		if (!m_shotVideoPath.IsEmpty() && v.path.CompareNoCase(m_shotVideoPath) == 0)
		{
			t.Format(L"(%d/%d)", m_shotDone, m_shotTotal);   // 추출 중
			pos = 0;
			found = true;
			break;
		}
		const int qp = ShotQueuePos(v.path);
		if (qp > 0 && (!found || qp < pos))
		{
			pos = qp;
			t.Format(L"(대기 %d)", pos);                      // 대기열 순번 (여러 파트면 가장 앞)
			found = true;
		}
	}
	if (!found)
		return false;
	if (text) *text = t;
	if (queuePos) *queuePos = pos;
	// 카드 전체의 왼쪽 아래 (연도별 보기 = 이미지만 있는 카드: 커버 이미지 왼쪽 아래, 여백을 좁게)
	CClientDC dc(this);
	CFont* pf = dc.SelectObject(&m_vcardSubFont);
	const int tw = dc.GetTextExtent(t).cx;
	dc.SelectObject(pf);
	const int margin = m_cardImageOnly ? DX(2) : DX(4);
	const int bh = m_vcardSubLine + DX(4);
	const int bottom = card.bottom - margin;
	out = CRect(card.left + margin, bottom - bh, card.left + margin + tw + DX(10), bottom);
	return true;
}

void CRuliTissueDlg::InvalidateShotCards()
{
	// 스크린샷 추출 진행 · 대기 순번 표시가 바뀜: 격자 + 연도별 보기
	if (m_grid.GetSafeHwnd())
		m_grid.Invalidate(FALSE);
	if (m_yearView.GetSafeHwnd() && m_yearView.IsWindowVisible())
		m_yearView.Invalidate(FALSE);
}

bool CRuliTissueDlg::GridDblClick(int g, const CRect& card, CPoint pt)
{
	if (VideoLabelActive())
	{
		const int part = GridHitPart(g, card, pt);
		if (part == kVideoCheckPart)
		{
			ToggleVideoCheck(g);   // 체크 칸 빠른 두 번 클릭 = 두 번 전환 (재생하지 않음)
			return true;
		}
		if (part >= kLabelActorPart)
		{
			// 배우 칩 더블클릭: 그 배우로 이동 (영상 상세 배우 칩과 같음)
			const std::vector<LabelChip> chips = LabelActorChips(GridRowOf(g), LabelColumns(card).actors);
			const int i = part - kLabelActorPart;
			if (i >= 0 && i < static_cast<int>(chips.size()) && chips[i].actor >= 0)
			{
				m_actorPopup.Hide();
				m_labelActorPopupOn = false;
				GoToActor(chips[i].actor);
			}
			return true;
		}
		return false;   // 줄 더블클릭 = 재생
	}
	if (VideoImageCardActive() && !m_cardImageOnly)
	{
		// [세로] 격자 · [월 모드]: 이미지만 그린 카드 배치로 (스크린샷 표시 자리 · 파트 칸 없음)
		m_cardImageOnly = true;
		const bool handled = GridDblClick(g, card, pt);
		m_cardImageOnly = false;
		return handled;
	}
	if (GridHitPart(g, card, pt) == kVideoCheckPart)
	{
		ToggleVideoCheck(g);   // 체크 칸 빠른 두 번 클릭 = 두 번 전환 (재생하지 않음)
		return true;
	}
	const int row = GridRowOf(g);   // 격자 칸 → 행 (연도별 보기는 칸 표가 없어 그대로)
	CRect badge;
	int pos = 0;
	if (!ShotBadgeRect(row, card, badge, nullptr, &pos) || !badge.PtInRect(pt))
	{
		// 분할 영상 합쳐 보기: 이미지 위 파트 칸 더블클릭 = 그 파트 재생 ([세로] 격자는 카드 전체가 파트 칸)
		if (!m_cardImageOnly || VideoImageCardActive())
		{
			const int z = PartZoneAt(g, card, pt);
			if (z >= 0)
			{
				SelectViewRow(m_gridParts[g][z]);
				GridActivate(g);
				return true;
			}
		}
		return false;
	}
	if (pos > 0)
	{
		// 대기 중인 영상: 대기열에서 뺌
		m_shotQueue.erase(m_shotQueue.begin() + (pos - 1));
		UpdateShotTitle();
		InvalidateShotCards();
	}
	else
		m_shotCancel = true;   // 추출 중인 영상: 멈춤 (지금 장면이 끝나면 멈추고 저장한 것은 남김) → 다음 대기 영상
	return true;
}

int CRuliTissueDlg::GridHoverZone(int /*row*/, const CRect& card, CPoint pt)
{
	// 영상 카드 이미지 영역 (DrawVideoCard 의 img 와 같음) - [세로] 격자는 카드 전체 (분할 영상 파트 칸 표시)
	if (VideoLabelActive())
		return LabelColumns(card).cover.PtInRect(pt) ? 1 : 0;   // [레이블]: 커버 칸
	const CRect img(card.left, card.top, card.right, VideoImageCardActive() ? card.bottom : card.top + m_vcardImgH);
	return img.PtInRect(pt) ? 1 : 0;
}

void CRuliTissueDlg::ClearVideoCovers()
{
	m_videoCovers.clear();
	m_coverUse.clear();
	m_coverPending.clear();
	++m_coverGen;   // 읽는 중이던 결과는 버림 (이미지가 바뀌었을 수 있음)
	if (m_coverQ)
	{
		std::lock_guard<std::mutex> lock(m_coverQ->mx);
		m_coverQ->q.clear();
	}
}

void CRuliTissueDlg::StopCoverThreads()
{
	if (m_coverQ)
	{
		{
			std::lock_guard<std::mutex> lock(m_coverQ->mx);
			m_coverQ->stop = true;
			m_coverQ->q.clear();
		}
		m_coverQ->cv.notify_all();
	}
	for (std::thread& th : m_coverThreads)
		if (th.joinable())
			th.join();
	m_coverThreads.clear();
	m_coverQ.reset();
	m_coverPending.clear();
	// 아직 처리하지 못한 결과 정리
	MSG msg;
	while (::PeekMessageW(&msg, GetSafeHwnd(), WM_APP_COVER_READY, WM_APP_COVER_READY, PM_REMOVE))
	{
		CoverResult* r = reinterpret_cast<CoverResult*>(msg.lParam);
		if (r && r->bmp) ::DeleteObject(r->bmp);
		delete r;
	}
}

LRESULT CRuliTissueDlg::OnCoverReady(WPARAM, LPARAM lParam)
{
	std::unique_ptr<CoverResult> r(reinterpret_cast<CoverResult*>(lParam));
	if (!r)
		return 0;
	if (r->gen != m_coverGen)
	{
		if (r->bmp) ::DeleteObject(r->bmp);   // 캐시를 비운 뒤 도착한 예전 결과
		return 0;
	}
	m_coverPending.erase(r->key);
	std::unique_ptr<CBitmap> bmp;
	if (r->bmp)
	{
		bmp = std::make_unique<CBitmap>();
		bmp->Attach(r->bmp);
	}
	m_videoCovers[r->key] = std::move(bmp);
	m_coverUse[r->key] = ++m_coverTick;
	InvalidateCoverItem(r->item);
	return 0;
}

void CRuliTissueDlg::NoteCoverLoading(int item)
{
	if (item < 0)
		return;
	m_loadAnimItems.insert(item);
	if (!m_loadAnimOn)
		m_loadAnimOn = SetTimer(kLoadAnimTimer, 50, nullptr) != 0;
}

void CRuliTissueDlg::InvalidateCoverItem(int item)
{
	if (item < 0)
		return;
	// 그 카드가 화면에 보이면 그 카드만 다시 그림 (전체를 다시 그리면 스크롤 중 깜빡이고 무거움)
	if (m_grid.GetSafeHwnd() && m_grid.IsWindowVisible())
	{
		CRect client;
		m_grid.GetClientRect(&client);
		for (size_t row = 0; row < m_view.size(); ++row)
		{
			if (m_view[row] != item)
				continue;
			CRect card;
			if (m_grid.GetCardRect(GridIdxOf(static_cast<int>(row)), card) && CRect().IntersectRect(&card, &client))
				m_grid.InvalidateRect(&card, FALSE);
			break;
		}
	}
	if (VideoListActive() && m_list.GetSafeHwnd() && m_list.IsWindowVisible())
	{
		// [리스트]: 그 줄의 커버 칸만 다시 그림
		for (size_t row = 0; row < m_view.size(); ++row)
			if (m_view[row] == item)
			{
				CRect rc;
				if (ListCoverRect(static_cast<int>(row), rc))
					m_list.InvalidateRect(&rc, FALSE);
				break;
			}
	}
	if (m_mode == MODE_COLLECTION && m_catGrid.GetSafeHwnd() && m_catGrid.IsWindowVisible())
		m_catGrid.Invalidate(FALSE);   // 컬렉션 카드의 대표 영상 이미지
	if (m_homeOn && m_homeView.GetSafeHwnd())
		m_homeView.InvalidateItem(item);   // 홈 카드 · 배너 (팝업 카드 포함)
	if (m_yearView.GetSafeHwnd() && m_yearView.IsWindowVisible())   // 연도별 보기도 그 카드만
	{
		for (size_t row = 0; row < m_view.size(); ++row)
			if (m_view[row] == item)
			{
				m_yearView.InvalidateItem(static_cast<int>(row));
				break;
			}
	}
}

void CRuliTissueDlg::GridPrefetch(int first, int last)
{
	// 화면 바로 위 · 아래 카드의 이미지를 미리 읽어 둠 (스크롤해서 보일 때 바로 그려지게)
	if (!m_grid.GetSafeHwnd() || m_vcardImgH <= 0)
		return;
	for (int g = first; g <= last; ++g)   // 격자 칸 (합쳐 보기면 카드의 첫 파트)
	{
		const int row = GridRowOf(g);
		if (row < 0 || row >= static_cast<int>(m_view.size()))
			continue;
		CRect card;
		if (!m_grid.GetCardRect(g, card) || card.Width() <= 0)
			continue;
		if (VideoLabelActive())
		{
			m_coverPortrait = true;   // [레이블]: 줄의 세로 커버 칸
			GetVideoCover(m_view[row], m_lrowCoverW, m_lrowCoverH, nullptr, true);
			m_coverPortrait = false;
		}
		else if (VideoPortraitActive())
		{
			m_coverPortrait = true;   // [세로] 격자: 카드 전체 = 세로로 자른 커버
			GetVideoCover(m_view[row], card.Width(), card.Height(), nullptr, true);
			m_coverPortrait = false;
		}
		else
			GetVideoCover(m_view[row], card.Width(), VideoWallActive() ? card.Height() : m_vcardImgH, nullptr, true);   // [월 모드]: 칸 전체 = 이미지
	}
}

bool CRuliTissueDlg::SplitPartName(const CString& path, CString& key, int& num)
{
	return CVideoLibrary::PartGroupKey(path, key, num);   // "ABC-123_2.mp4" → 묶음 키 + 순번 2
}

void CRuliTissueDlg::BuildMergeKeys() const
{
	// 항목 → 분할 묶음 키 (같은 묶음 파일이 2개 이상일 때만)
	const size_t n = m_lib.items.size();
	m_mergeKeys.assign(n, CString());
	std::map<CString, int> total;
	for (size_t i = 0; i < n; ++i)
	{
		CString key;
		int num = 0;
		if (SplitPartName(m_lib.items[i].path, key, num))
		{
			key.MakeLower();
			m_mergeKeys[i] = key;
			++total[key];
		}
	}
	for (CString& k : m_mergeKeys)
		if (!k.IsEmpty() && total[k] < 2)
			k.Empty();
}

bool CRuliTissueDlg::CountOnce(std::set<CString>& seen, int idx, const CString& scope) const
{
	if (!m_mergeParts)
		return true;
	if (m_mergeKeys.size() != m_lib.items.size())
		BuildMergeKeys();
	if (idx < 0 || idx >= static_cast<int>(m_mergeKeys.size()) || m_mergeKeys[idx].IsEmpty())
		return true;
	return seen.insert(scope + L'\x1F' + m_mergeKeys[idx]).second;
}

int CRuliTissueDlg::CountWorks(const std::vector<int>& idxs) const
{
	std::set<CString> seen;
	int n = 0;
	for (int i : idxs)
		if (CountOnce(seen, i))
			++n;
	return n;
}

// ---------------------------------------------------------------------------
// 미리보기 이미지

void CRuliTissueDlg::UpdatePreview(int idx)
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
	{
		m_preview.Clear();
		m_preview.SetPlaceholder(L"동영상을 선택하세요.");
		m_staticImage.SetWindowText(L"");
		return;
	}

	const VideoItem& v = m_lib.items[idx];
	const CString image = FindImageFor(v.path);
	if (image.IsEmpty())
	{
		// 이동식 디스크 연결 안 됨: 커버 캐시가 있으면 그것을
		const CString cached = m_lib.CoverCacheFile(v.path);
		if (!cached.IsEmpty() && ::PathFileExistsW(cached))
		{
			m_preview.SetImageFile(cached, true);
			m_preview.SetDimmed(IsItemOffline(idx));   // 연결 안 됨: 카드처럼 반투명
			m_staticImage.SetWindowText(L"이미지: 커버 캐시 (이동식 디스크 연결 안 됨)");
			return;
		}
		m_preview.Clear();
		CString stem = v.FileName();
		::PathRemoveExtensionW(stem.GetBuffer());
		stem.ReleaseBuffer();
		m_preview.SetPlaceholder(L"이미지 없음\n\n같은 폴더에 '" + stem +
			L".jpg' (또는 .png / .webp / .bmp / .gif) 파일을 두면 여기에 표시됩니다.");
		m_staticImage.SetWindowText(L"이미지: 없음");
		return;
	}

	m_preview.SetImageFile(image, true);   // 영상 이미지 (SFW: 모자이크)
	m_preview.SetDimmed(IsItemOffline(idx));   // 연결 안 된 이동식 디스크 영상: 반투명
	m_staticImage.SetWindowText(L"이미지: " + CString(::PathFindFileNameW(image)));
}

// ---------------------------------------------------------------------------
// 폴더

void CRuliTissueDlg::OnBnClickedAddFolder()
{
	// [폴더 관리]: 등록 폴더를 칩 목록으로 보여 주는 창 (추가 · 제거 · 탐색기로 열기)
	m_folderPopup.Hide();
	CFolderManageDlg dlg(this);
	dlg.m_getItems = [this]()
	{
		std::vector<CFolderChipList::Item> items;
		for (const FolderRow& r : BuildFolderRows())
		{
			CFolderChipList::Item it;
			it.path = r.path;
			it.tag = r.tag;
			it.removable = r.removable;
			it.offline = r.offline;
			items.push_back(it);
		}
		return items;
	};
	dlg.m_onAdd = [this]() { return AddFolderInteractive(); };
	dlg.m_onRemove = [this](int i) { return RemoveFolderAt(i); };
	dlg.m_onRefreshState = [this]() { m_lib.UpdateRemovableState(); };   // 드라이브 문자 변경(경로 바꿈)은 메인 창의 장치 알림 처리가 함
	dlg.m_onOpen = [this](int i)
	{
		if (i >= 0 && i < static_cast<int>(m_lib.folders.size()))
			::ShellExecuteW(m_hWnd, L"open", m_lib.folders[i], nullptr, nullptr, SW_SHOWNORMAL);
	};
	dlg.DoModal();
}

// 등록 폴더 + 상태 (폴더 관리 창 목록 · [폴더 관리] 버튼 팝업 공용)
std::vector<CRuliTissueDlg::FolderRow> CRuliTissueDlg::BuildFolderRows()
{
	std::vector<FolderRow> rows;
	for (const CString& f : m_lib.folders)
	{
		FolderRow r;
		r.path = f;
		r.removable = m_lib.IsRemovableFolder(f);
		if (r.removable)
		{
			r.offline = !m_lib.RemovableConnected(f);
			r.tag = r.offline ? L"[이동식 디스크 - 연결 안 됨]" : L"[이동식 디스크]";
		}
		else if (::GetFileAttributesW(f) == INVALID_FILE_ATTRIBUTES)
		{
			r.offline = true;
			r.tag = L"[찾을 수 없음]";
		}
		rows.push_back(r);
	}
	return rows;
}

// 팝업 배치 (가로: 여백 · 아이콘 · 경로 · 상태 · 여백, 세로: 제목 + 폴더 줄)
CSize CRuliTissueDlg::FolderPopupLayout(CDC* dc)
{
	const int lineH = dc->GetTextExtent(L"Ag가").cy;
	const int pad = 10, rowH = lineH + 8, icon = lineH + 2, gap = 8;
	CFont* old = dc->SelectObject(&m_cardNameFont);
	CString title;
	title.Format(L"등록 폴더 %d개", static_cast<int>(m_folderPopupRows.size()));
	int w = dc->GetTextExtent(title).cx;
	const int titleH = dc->GetTextExtent(L"Ag가").cy;
	dc->SelectObject(old);
	for (const FolderRow& r : m_folderPopupRows)
	{
		int rw = icon + gap + dc->GetTextExtent(r.path).cx;
		if (!r.tag.IsEmpty())
			rw += gap + dc->GetTextExtent(r.tag).cx;
		w = (std::max)(w, rw);
	}
	if (m_folderPopupRows.empty())
		w = (std::max)(w, static_cast<int>(dc->GetTextExtent(L"등록된 폴더가 없습니다. 눌러서 폴더를 추가하세요.").cx));
	const int rows = (std::max)(1, static_cast<int>(m_folderPopupRows.size()));
	w = (std::min)(w + pad * 2, (std::max)(300, ::GetSystemMetrics(SM_CXSCREEN) * 2 / 3));   // 너무 긴 경로는 화면 2/3 에서 자름 (끝 … )
	return CSize(w + 2, pad + titleH + 6 + rows * rowH + pad - 4 + 2);
}

void CRuliTissueDlg::ShowFolderPopup()
{
	CWnd* btn = GetDlgItem(IDC_BTN_ADDFOLDER);
	if (!btn || !m_folderPopup.GetSafeHwnd())
		return;
	m_folderPopup.m_back = TCOL(TC_COMBO);   // 테마가 바뀌었을 수 있음
	m_lib.UpdateRemovableState();   // 이동식 디스크 연결 상태를 지금 기준으로
	m_folderPopupRows = BuildFolderRows();
	CSize size;
	{
		CClientDC dc(this);
		CFont* old = dc.SelectObject(GetFont());
		size = FolderPopupLayout(&dc);
		dc.SelectObject(old);
	}
	CRect anchor;
	btn->GetWindowRect(&anchor);
	m_folderPopup.ShowNear(anchor, size);
	m_folderPopup.Invalidate(FALSE);
}

bool CRuliTissueDlg::AddFolderInteractive()
{
	CFolderPickerDialog dlg(nullptr, 0, this);
	dlg.m_ofn.lpstrTitle = L"동영상 폴더 선택";
	if (dlg.DoModal() != IDOK)
		return false;

	const CString folder = dlg.GetFolderPath();
	if (folder.IsEmpty())
		return false;

	// 이동식 디스크 지정: 디스크를 뺀 채로 실행 · 새로고침해도 영상 정보를 지우지 않고, 드라이브 문자가 바뀌어도 다시 연결
	bool removable = false;
	{
		wchar_t root[MAX_PATH] = {};
		wcsncpy_s(root, folder, _TRUNCATE);
		::PathStripToRootW(root);
		const bool looksRemovable = (::GetDriveTypeW(root) == DRIVE_REMOVABLE) || m_lib.IsRemovableFolder(folder);
		const int r = AfxMessageBox(L"이 폴더가 이동식 디스크(USB 메모리 · 외장 하드 등)에 있습니까?\n\n"
			L"[예] 이동식 디스크로 등록\n"
			L"  · 디스크를 뺀 채로 프로그램을 켜거나 새로고침해도 그 영상 정보가 지워지지 않음\n"
			L"  · 드라이브 문자가 바뀌어도(E: → F:) 같은 디스크를 찾아 다시 연결\n"
			L"  · 영상 카드 이미지에 \"이동식 디스크\" 표시\n"
			L"[아니요] 일반 폴더로 등록",
			MB_YESNOCANCEL | MB_ICONQUESTION | (looksRemovable ? MB_DEFBUTTON1 : MB_DEFBUTTON2));
		if (r == IDCANCEL)
			return false;
		removable = (r == IDYES);
	}

	CommitDetails();
	const CString keep = (m_curItem >= 0) ? m_lib.items[m_curItem].path : CString();

	int added = 0;
	{
		CWaitCursor wait;
		BeginLibraryChange();
		added = m_lib.AddFolder(folder, removable);
		m_lib.SyncActorsFromVideos();   // 폴더 구조로 찾은 배우/스튜디오를 목록에 추가
		m_lib.SyncNamedFromVideos();
		m_lib.Save();
		ApplyFilter();
		SelectPath(keep);
	}

	CString msg;
	msg.Format(L"'%s'\n\n새 동영상 %d개를 임시 목록에 추가했습니다.\n영상 정보를 저장하면 DB에 등록됩니다.", static_cast<LPCWSTR>(folder), added);
	AfxMessageBox(msg, MB_ICONINFORMATION);
	return true;
}

void CRuliTissueDlg::OnBnClickedRemoveFolder()
{
	OnBnClickedAddFolder();   // 예전 [폴더 제거] → 폴더 관리 창
}

bool CRuliTissueDlg::RemoveFolderAt(int idx)
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.folders.size()))
		return false;
	const size_t index = static_cast<size_t>(idx);
	CString msg;
	msg.Format(L"'%s' 폴더를 목록에서 제거할까요?\n\n"
		L"※ 실제 파일은 삭제되지 않지만, 해당 동영상의 별점·태그·메모 정보는 사라집니다.",
		static_cast<LPCWSTR>(m_lib.folders[index]));
	if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION) != IDYES)
		return false;

	CWaitCursor wait;
	BeginLibraryChange();
	m_lib.RemoveFolder(index);
	m_lib.Save();
	ApplyFilter();
	return true;
}

void CRuliTissueDlg::OnVideoRefreshItem()
{
	// 선택한 영상만 새로고침: 영상 이미지(커버) · 해상도/재생 시간 · 파일 크기/수정일 · 스크린샷을 다시 읽음 (나눠진 영상은 묶음 전체)
	//  - 전체 [새로고침] 과 달리 폴더를 다시 훑지 않고, DB 의 정보(제목 · 배우 · 태그 …)는 바꾸지 않음
	const int idx = GetSelectedItem();
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()) || IsItemOffline(idx))
		return;
	CommitDetails();
	std::vector<size_t> targets{ static_cast<size_t>(idx) };
	for (size_t s : m_lib.PartSiblings(static_cast<size_t>(idx)))
		targets.push_back(s);
	int missing = 0;
	for (size_t t : targets)
	{
		VideoItem& v = m_lib.items[t];
		CString low = v.path;
		low.MakeLower();
		// 커버 이미지 (카드 크기별 캐시: "경로|폭x높이")
		const CString prefix = low + L"|";
		for (auto it = m_videoCovers.begin(); it != m_videoCovers.end(); )
			it = (it->first.Left(prefix.GetLength()) == prefix) ? m_videoCovers.erase(it) : std::next(it);
		for (auto it = m_coverUse.begin(); it != m_coverUse.end(); )
			it = (it->first.Left(prefix.GetLength()) == prefix) ? m_coverUse.erase(it) : std::next(it);
		for (auto it = m_coverPending.begin(); it != m_coverPending.end(); )
			it = (it->Left(prefix.GetLength()) == prefix) ? m_coverPending.erase(it) : std::next(it);
		m_thumbIndex.erase(CVideoLibrary::MakeKey(v.path));
		// 해상도 · 재생 시간 (카드 · 상세)
		m_cardMedia.erase(low);
		m_cardMediaRequested.erase(low);
		m_mediaInfo.Forget(v.path);
		// 파일 크기 · 수정일
		WIN32_FILE_ATTRIBUTE_DATA fa = {};
		if (::GetFileAttributesExW(v.path, GetFileExInfoStandard, &fa))
		{
			v.size = (static_cast<ULONGLONG>(fa.nFileSizeHigh) << 32) | fa.nFileSizeLow;
			v.modified = (static_cast<ULONGLONG>(fa.ftLastWriteTime.dwHighDateTime) << 32) | fa.ftLastWriteTime.dwLowDateTime;
		}
		else
			++missing;
	}
	// 스크린샷 (축소 이미지 · 목록 다시 읽기)
	m_shotThumbs.clear();
	m_shotFiles.clear();
	m_shotVideo.Empty();
	m_lib.Save();

	m_grid.Invalidate(FALSE);
	if (m_yearView.GetSafeHwnd() && m_yearView.IsWindowVisible())
		m_yearView.Invalidate(FALSE);
	if (m_curItem >= 0)
		ShowDetails(m_curItem);   // 상세 이미지 · 해상도 · 스크린샷 다시
	RefreshShotStrip();
	UpdateStatus();
	CString s;
	s.Format(L"새로고침: %s%s", static_cast<LPCWSTR>(m_lib.items[idx].FileName()),
		targets.size() > 1 ? static_cast<LPCWSTR>(CString(L" (나눠진 파일 묶음 전체)")) : L"");
	if (missing > 0)
	{
		CString m;
		m.Format(L" - 파일을 찾지 못한 영상 %d개", missing);
		s += m;
	}
	m_staticStatus.SetWindowText(s);
}

bool CRuliTissueDlg::RunLibraryScan(LibScanProgress& prog, const std::function<void()>& work, bool startup)
{
	std::atomic<bool> done{ false };
	std::thread th([&]()
	{
		try { work(); }
		catch (...) { prog.cancel = true; }   // 실패하면 건너뛴 것과 같게 (결과를 쓰지 않음)
		done = true;
	});
	// 금방 끝나면(보통 시작) 창 없이 - 0.5초 넘으면 진행 창
	const ULONGLONG t0 = ::GetTickCount64();
	while (!done && ::GetTickCount64() - t0 < 500)
		::Sleep(15);
	if (!done)
	{
		CScanProgressDlg dlg(prog, done, startup ? CScanProgressDlg::kStartup : CScanProgressDlg::kRefresh, this);
		dlg.DoModal();   // done 이 되면 저절로 닫힘
	}
	th.join();
	return !prog.cancel;
}

int CRuliTissueDlg::RelinkOnStartupWithProgress()
{
	// 이동식 디스크 드라이브 문자 맞추기는 목록(경로)을 바꾸므로 화면 스레드에서 먼저
	int n = m_lib.RemapRemovableDrives();
	// 등록 폴더 연결 확인 · 파일 확인 · (없어진 영상이 있으면) 폴더 스캔: 읽기만 - 백그라운드
	//  절전 중인 디스크 · 네트워크 드라이브는 여기서 오래 걸릴 수 있음 → 진행 창에 단계와 "응답 기다리는 중" 표시
	LibScanProgress prog;
	bool missing = false;
	std::vector<VideoItem> scanned;
	const CVideoLibrary& lib = m_lib;
	RunLibraryScan(prog, [&]()
	{
		missing = lib.StartupFindMissing(&prog);
		if (missing && !prog.cancel)
			lib.ScanFolders(scanned, &prog);
	}, true);
	if (prog.cancel)
	{
		m_startupRelinkSkipped = true;   // 없어진 영상 정보는 그대로 남음 - 다음 실행 · [새로고침] 때 다시
		return n;
	}
	if (missing)
	{
		CWaitCursor wait;
		n += m_lib.RelinkMoved(scanned);   // 목록을 바꾸는 부분은 화면 스레드에서 (빠름)
	}
	return n;
}

void CRuliTissueDlg::OnBnClickedRefresh()
{
	CommitDetails();
	const CString keep = (m_curItem >= 0) ? m_lib.items[m_curItem].path : CString();

	int added = 0, removed = 0, relinked = 0;
	BeginLibraryChange();
	m_lib.RemapRemovableDrives();   // 이동식 디스크 드라이브 문자 변경 반영 (경로를 바꿈 - 화면 스레드에서)
	// 등록 폴더 스캔은 백그라운드 + 진행 창 (오래 걸리면) - [중단]하면 목록을 바꾸지 않음
	LibScanProgress prog;
	std::vector<VideoItem> scanned;
	const CVideoLibrary& lib = m_lib;
	if (!RunLibraryScan(prog, [&]() { lib.ScanFolders(scanned, &prog); }, false))
	{
		ApplyFilter();
		SelectPath(keep);
		m_staticStatus.SetWindowText(L"새로고침을 중단했습니다 (목록은 바뀌지 않았습니다).");
		return;
	}
	{
		CWaitCursor wait;
		m_lib.Refresh(added, removed, &relinked, &scanned);   // 경로가 바뀐 파일은 기존 정보에 다시 연결
		m_lib.SyncActorsFromVideos();   // 폴더 구조로 찾은 배우/스튜디오를 목록에 추가
		m_lib.SyncNamedFromVideos();
		ResetThumbnails();   // 이미지가 추가/변경됐을 수 있음
		m_lib.Save();
		ApplyFilter();
		SelectPath(keep);
	}

	CString s;
	s.Format(L"새로고침 완료: 경로가 바뀐 파일 %d개 다시 연결, 새 파일 %d개 임시 목록에 추가, 없어진 파일 %d개 제거 (임시 %d개는 정보를 저장하면 DB 등록)",
		relinked, added, removed, m_lib.PendingCount());
	m_staticStatus.SetWindowText(s);
}

// ---------------------------------------------------------------------------
// 파일 작업

void CRuliTissueDlg::OnBnClickedRename()
{
	const int row = GetSelectedRow();
	if (row < 0)
	{
		AfxMessageBox(L"이름을 바꿀 동영상을 선택하세요.", MB_ICONINFORMATION);
		return;
	}
	{
		// 격자 보기: 입력 창으로 이름 변경
		CInputDlg dlg(m_lib.items[m_view[row]].FileName(), this);
		if (dlg.DoModal() == IDOK)
			RenameRow(row, dlg.m_value);
		m_grid.SetFocus();
	}
}

void CRuliTissueDlg::OnLvnBeginLabelEdit(NMHDR* pNMHDR, LRESULT* pResult)
{
	UNREFERENCED_PARAMETER(pNMHDR);
	// 클릭만으로 편집 모드에 들어가지 않도록 [이름 변경]/F2 에서만 허용
	*pResult = m_allowLabelEdit ? FALSE : TRUE;
	m_allowLabelEdit = false;
}

void CRuliTissueDlg::OnLvnEndLabelEdit(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLVDISPINFO* p = reinterpret_cast<NMLVDISPINFO*>(pNMHDR);
	*pResult = FALSE;   // 가상 목록이므로 텍스트는 데이터에서 다시 읽음

	if (!p->item.pszText)   // 취소(ESC)
		return;
	RenameRow(p->item.iItem, p->item.pszText);
}

void CRuliTissueDlg::RenameRow(int row, CString newName)
{
	if (row < 0 || row >= static_cast<int>(m_view.size()))
		return;

	const int idx = m_view[row];
	VideoItem& v = m_lib.items[idx];

	newName.Trim();
	if (newName.IsEmpty())
		return;
	if (newName.FindOneOf(L"\\/:*?\"<>|") >= 0)
	{
		AfxMessageBox(L"파일 이름에 다음 문자는 사용할 수 없습니다.\n\\ / : * ? \" < > |", MB_ICONWARNING);
		return;
	}

	const CString oldName = v.FileName();
	if (newName == oldName)
		return;

	// 확장자를 지운 경우 원래 확장자를 유지
	if (*::PathFindExtensionW(newName) == 0)
		newName += ::PathFindExtensionW(v.path);

	const CString dir = v.path.Left(v.path.GetLength() - oldName.GetLength());
	const CString newPath = dir + newName;

	if (newPath.CompareNoCase(v.path) != 0 && ::PathFileExistsW(newPath))
	{
		AfxMessageBox(L"같은 이름의 파일이 이미 있습니다.", MB_ICONWARNING);
		return;
	}

	const CString oldPath = v.path;
	const CString oldImage = FindImageFor(oldPath);
	const CString oldVImage = FindVerticalImageFor(oldPath);   // 세로 커버 (파일명_V)
	if (idx == m_curItem)
		m_preview.Clear();

	if (!MoveFileWithRetry(oldPath, newPath))
	{
		AfxMessageBox(L"이름을 바꾸지 못했습니다.\n" + LastErrorText(::GetLastError()), MB_ICONERROR);
		if (idx == m_curItem) UpdatePreview(idx);
		return;
	}
	m_thumbIndex.erase(CVideoLibrary::MakeKey(oldPath));
	v.path = newPath;
	CarryPreviewFiles(oldPath, newPath);   // 미리보기 영상 · 커버 캐시는 경로로 이름이 정해지므로 함께 (안 하면 미리보기가 사라진 것처럼 보임)

	// 같은 이름의 이미지 파일도 함께 이름 변경
	if (!oldImage.IsEmpty())
	{
		CString newImage;
		if (oldImage.GetLength() > oldPath.GetLength() &&
			_wcsnicmp(oldImage, oldPath, oldPath.GetLength()) == 0)
		{
			// movie.mp4.jpg 형식
			newImage = newPath + oldImage.Mid(oldPath.GetLength());
		}
		else
		{
			// movie.jpg 형식
			CString newStem = newPath;
			::PathRemoveExtensionW(newStem.GetBuffer());
			newStem.ReleaseBuffer();
			newImage = newStem + ::PathFindExtensionW(oldImage);
		}

		if (newImage.CompareNoCase(oldImage) != 0)
		{
			if (::PathFileExistsW(newImage) && newImage.CompareNoCase(oldImage) != 0)
				AfxMessageBox(L"동영상 이름은 바꿨지만, 같은 이름의 이미지 파일이 이미 있어 이미지 이름은 바꾸지 않았습니다.", MB_ICONWARNING);
			else if (!MoveFileWithRetry(oldImage, newImage))
				AfxMessageBox(L"동영상 이름은 바꿨지만, 이미지 이름은 바꾸지 못했습니다.\n" + LastErrorText(::GetLastError()), MB_ICONWARNING);
		}
	}
	// 세로 커버 "파일명_V.jpg" 도 새 파일명으로 (확장자를 뺀 이름 그대로 붙은 것만 - '_' 왼쪽 이름으로 찾은 공용 세로 커버는 그대로)
	if (!oldVImage.IsEmpty())
	{
		CString oldStem = oldPath, newStem = newPath;
		::PathRemoveExtensionW(oldStem.GetBuffer());
		oldStem.ReleaseBuffer();
		::PathRemoveExtensionW(newStem.GetBuffer());
		newStem.ReleaseBuffer();
		const CString prefix = oldStem + L"_V";
		if (oldVImage.GetLength() > prefix.GetLength() && _wcsnicmp(oldVImage, prefix, prefix.GetLength()) == 0
			&& oldVImage[prefix.GetLength()] == L'.')
		{
			const CString newV = newStem + L"_V" + oldVImage.Mid(prefix.GetLength());
			if (newV.CompareNoCase(oldVImage) != 0 && !::PathFileExistsW(newV))
				MoveFileWithRetry(oldVImage, newV);
		}
	}

	m_lib.Save();
	if (idx == m_curItem)
	{
		m_staticName.SetWindowText(v.FileName());
		UpdatePreview(idx);
	}
	m_list.RedrawItems(row, row);
	m_grid.Invalidate(FALSE);
}

void CRuliTissueDlg::OnBnClickedDelete()
{
	if (m_homeOn)
	{
		AfxMessageBox(L"홈에서는 DB 삭제를 할 수 없습니다.\n카드 오른쪽 클릭 [영상 탭에서 보기]로 영상 탭에서 고른 뒤 삭제하세요.", MB_ICONINFORMATION);
		return;
	}
	// 선택한 영상의 DB 정보(제목/별점/배우/스튜디오/발매일/태그/메모)만 삭제 - 파일은 그대로 둠
	const int row = GetSelectedRow();
	const int idx = GetSelectedItem();
	if (idx < 0)
	{
		AfxMessageBox(L"DB에서 삭제할 동영상을 선택하세요.", MB_ICONINFORMATION);
		return;
	}

	if (IsItemChecked(idx))
	{
		OnVideoDeleteChecked();   // 선택한 영상이 체크되어 있으면 체크한 영상 모두 (메뉴 "DB에서 삭제(건수)" 와 같음)
		return;
	}
	const VideoItem old = m_lib.items[idx];
	const bool exists = ::PathFileExistsW(old.path) != FALSE;
	CString msg;
	if (old.pending)
		msg.Format(L"임시 항목을 목록에서 뺄까요?\n(파일은 삭제되지 않으며, 다음 폴더 스캔 때 다시 임시 항목으로 나타납니다)\n\n%s",
			static_cast<LPCWSTR>(old.path));
	else if (exists)
		msg.Format(L"선택한 영상의 DB 정보를 삭제할까요?\n(파일은 삭제되지 않고 임시 항목으로 돌아갑니다)\n\n%s",
			static_cast<LPCWSTR>(old.path));
	else
		msg.Format(L"선택한 영상의 DB 정보를 삭제할까요?\n(파일이 없어서 목록에서도 빠집니다)\n\n%s",
			static_cast<LPCWSTR>(old.path));
	if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
		return;

	BeginLibraryChange();
	if (!old.pending && exists)
	{
		// 저장된 정보는 모두 지우고 스캔으로 처음 찾은 상태(임시 항목)로 되돌림
		VideoItem fresh;
		fresh.path = old.path;
		fresh.size = old.size;
		fresh.modified = old.modified;
		fresh.prevKey = old.prevKey;   // 같은 파일 → 미리보기는 그대로
		fresh.pending = true;
		m_lib.ApplyFolderStructure(fresh);   // 폴더 구조/이름의 배우·스튜디오·발매일은 다시 자동 지정
		m_lib.items[idx] = fresh;
	}
	else
	{
		m_lib.items.erase(m_lib.items.begin() + idx);
	}
	m_lib.Save();
	ApplyFilter();

	// 같은 자리(없으면 마지막) 항목 선택
	if (!m_view.empty())
	{
		const int next = (std::min)((std::max)(row, 0), static_cast<int>(m_view.size()) - 1);
		m_list.SetItemState(next, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
		m_list.EnsureVisible(next, FALSE);
	}
}

void CRuliTissueDlg::OnBnClickedOpenDb()
{
	// 라이브러리(DB) 파일이 있는 폴더를 탐색기로 열고 파일을 선택
	CommitDetails();
	m_lib.Save();   // 최신 내용이 파일에 있도록

	const CString path = CVideoLibrary::GetDataFilePath();   // <실행 파일 폴더>\library.vmdb (정보 + 이미지 하나로)
	if (::PathFileExistsW(path))
	{
		PIDLIST_ABSOLUTE pidl = ::ILCreateFromPathW(path);
		if (pidl)
		{
			::SHOpenFolderAndSelectItems(pidl, 0, nullptr, 0);
			::ILFree(pidl);
			return;
		}
	}

	// 파일이 없으면 폴더만 열기
	CString folder = path;
	::PathRemoveFileSpecW(folder.GetBuffer());
	folder.ReleaseBuffer();
	::ShellExecuteW(m_hWnd, L"open", folder, nullptr, nullptr, SW_SHOWNORMAL);
}

void CRuliTissueDlg::OnBnClickedExplorer()
{
	if (m_homeOn)
	{
		const int h = m_homeView.SelectedItem();
		if (h < 0)
			AfxMessageBox(L"홈에서 영상 카드를 고르세요.", MB_ICONINFORMATION);
		else if (!IsItemOffline(h))
			HomeSelectInExplorer(m_hWnd, m_lib.items[h].path);
		return;
	}
	const int idx = GetSelectedItem();
	if (idx < 0)
	{
		AfxMessageBox(L"동영상을 선택하세요.", MB_ICONINFORMATION);
		return;
	}
	if (IsItemOffline(idx))
		return;   // 연결 안 된 이동식 디스크 영상: 아무 동작 안 함 (더블클릭 · Enter · Space 포함)

	const CString path = m_lib.items[idx].path;
	PIDLIST_ABSOLUTE pidl = ::ILCreateFromPathW(path);
	if (pidl)
	{
		::SHOpenFolderAndSelectItems(pidl, 0, nullptr, 0);
		::ILFree(pidl);
	}
	else
	{
		CString args = L"/select,\"" + path + L"\"";
		::ShellExecuteW(m_hWnd, L"open", L"explorer.exe", args, nullptr, SW_SHOWNORMAL);
	}
}

void CRuliTissueDlg::OnBnClickedOpenDefault()
{
	if (m_homeOn)
	{
		// 홈: 고른 카드를 재생
		const int h = m_homeView.SelectedItem();
		if (h < 0)
			AfxMessageBox(L"홈에서 영상 카드를 고르세요.", MB_ICONINFORMATION);
		else
			PlayFromHome(h);
		return;
	}
	const int idx = GetSelectedItem();
	if (idx < 0)
	{
		AfxMessageBox(L"동영상을 선택하세요.", MB_ICONINFORMATION);
		return;
	}
	if (IsItemOffline(idx))
		return;   // 연결 안 된 이동식 디스크 영상: 아무 동작 안 함 (더블클릭 · Enter · Space 포함)

	const CString path = m_lib.items[idx].path;
	if (!::PathFileExistsW(path))
	{
		AfxMessageBox(L"파일이 존재하지 않습니다.\n[새로고침]으로 목록을 갱신하세요.", MB_ICONWARNING);
		return;
	}
	if (BuiltinPlayerEnabled() && CMpvPlayer::Available())
	{
		EnterPlayer(idx);   // 내장 플레이어 (격자 자리)
		return;
	}
	OpenExternal(idx);
}

void CRuliTissueDlg::OpenExternal(int idx)
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
		return;
	const HINSTANCE h = ::ShellExecuteW(m_hWnd, L"open", m_lib.items[idx].path, nullptr, nullptr, SW_SHOWNORMAL);
	if (reinterpret_cast<INT_PTR>(h) <= 32)
		AfxMessageBox(L"기본 프로그램으로 열지 못했습니다.", MB_ICONWARNING);
	else
		RecordPlay(idx);   // 외부 플레이어: 얼마나 봤는지 알 수 없음 → 열 때 1회
}

// ---------------------------------------------------------------------------
// 재생 기록 (재생 횟수 · 마지막 재생)

// ---------------------------------------------------------------------------
// 내장 플레이어

// ---------------------------------------------------------------------------
// 홈 탭 (맨 왼쪽 [홈] 버튼 - 넷플릭스 홈처럼 추천 배너 + 영상 카드 줄 + 한눈에 보기)

// ---------------------------------------------------------------------------
// 오른쪽 클릭 메뉴

void CRuliTissueDlg::OnContextMenu(CWnd* pWnd, CPoint point)
{
	if (m_playInfo.GetSafeHwnd() && pWnd->GetSafeHwnd() == m_playInfo.GetSafeHwnd())
	{
		// 영상 상세 재생 기록 오른쪽 클릭: [초기화] (물방울 카운트와 같음) - 재생 횟수 · 마지막 재생 지움 (분할 영상은 묶음 전체)
		if (m_curItem < 0 || m_curItem >= static_cast<int>(m_lib.items.size()) || IsItemOffline(m_curItem))
			return;
		const VideoItem& v = m_lib.items[m_curItem];
		const bool has = (v.playCount > 0 || !v.lastPlayed.IsEmpty());
		if (point.x == -1 && point.y == -1)
		{
			CRect wr;
			m_playInfo.GetWindowRect(&wr);
			point = wr.TopLeft();
		}
		CMenu menu;
		menu.CreatePopupMenu();
		menu.AppendMenu(MF_STRING | (has ? 0 : MF_GRAYED), ID_VIDEO_CLEARPLAY, L"초기화");
		const UINT cmd = DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, point.x, point.y, this);
		if (cmd == ID_VIDEO_CLEARPLAY)
			ClearPlayRecords({ m_curItem });
		return;
	}
	if (pWnd->GetSafeHwnd() == m_actorChips.GetSafeHwnd())
	{
		// 영상 상세의 배우 칩 오른쪽 클릭: 이름/별칭 고르기 메뉴 (칩이 아닌 곳은 메뉴 없음)
		if (point.x == -1 && point.y == -1)
			return;
		CPoint pt = point;
		m_actorChips.ScreenToClient(&pt);
		const int chip = m_actorChips.ChipAt(pt);
		if (chip >= 0)
		{
			m_actorPopup.Hide();
			OnActorChipMenu(chip, point);
		}
		return;
	}
	if (pWnd->GetSafeHwnd() == m_tagChips.GetSafeHwnd())
	{
		// 영상 상세의 태그 칩: [태그 관리...] (오른쪽 클릭한 칩이 있으면 관리 창에서 그 태그 선택)
		CString select;
		if (point.x == -1 && point.y == -1)
		{
			CRect r;
			m_tagChips.GetWindowRect(&r);
			point = CPoint(r.left + DX(10), r.top + r.Height() / 2);
		}
		else
		{
			CPoint pt = point;
			m_tagChips.ScreenToClient(&pt);
			const int chip = m_tagChips.ChipAt(pt);
			if (chip >= 0 && chip < static_cast<int>(m_tagChips.Tags().size()))
				select = m_tagChips.Tags()[chip];
		}
		CMenu menu;
		menu.CreatePopupMenu();
		menu.AppendMenu(MF_STRING, 1, L"태그 관리...");
		const UINT cmd = DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD, point.x, point.y, this);
		if (cmd == 1)
			OpenListManager(LIST_TAG, select);
		return;
	}
	if (pWnd->GetSafeHwnd() == m_studioCard.GetSafeHwnd() || (m_labelCard.GetSafeHwnd() && pWnd->GetSafeHwnd() == m_labelCard.GetSafeHwnd()))
	{
		// 영상 상세의 제작사 카드 / 레이블 카드 (따로 한 줄씩): 변경 · 영상 보기 · 관리 · 비우기
		if (m_curItem < 0)
			return;
		const bool labelCard = (m_labelCard.GetSafeHwnd() && pWnd->GetSafeHwnd() == m_labelCard.GetSafeHwnd());
		CString studio;
		m_editStudio.GetWindowText(studio);
		studio.Trim();
		const CString labelName = LabelRowShown() ? m_labelChips.Tags()[0] : CString();
		const bool has = labelCard ? !labelName.IsEmpty() : !studio.IsEmpty();
		const UINT ro = IsItemOffline(m_curItem) ? MF_GRAYED : 0;   // 연결 안 된 이동식 디스크: 변경 · 비우기 막음
		if (point.x == -1 && point.y == -1)
		{
			CRect r;
			pWnd->GetWindowRect(&r);
			point = r.CenterPoint();
		}
		CMenu menu;
		menu.CreatePopupMenu();
		if (labelCard)
		{
			// 레이블 카드: 레이블 = 품번 DB 의 레이블 칸 (영상에서 직접 바꾸지 않음)
			menu.AppendMenu(MF_STRING, 7, L"품번 관리...");
			menu.AppendMenu(MF_STRING | (has ? 0 : MF_GRAYED), 2, L"이 레이블의 영상 보기");
			menu.SetDefaultItem(7);
		}
		else
		{
			menu.AppendMenu(MF_STRING | ro, 1, L"제작사 변경...\t더블클릭");
			menu.AppendMenu(MF_STRING | (has ? 0 : MF_GRAYED), 2, L"이 제작사의 영상 보기");
			menu.AppendMenu(MF_SEPARATOR);
			menu.AppendMenu(MF_STRING, 6, L"제작사 관리...");
			menu.AppendMenu(MF_SEPARATOR);
			menu.AppendMenu(MF_STRING | ((has && !ro) ? 0 : MF_GRAYED), 3, L"제작사 비우기");
			if (!ro)
				menu.SetDefaultItem(1);
		}
		const UINT cmd = DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD, point.x, point.y, this);
		if (cmd == 7)
			OnManageSeries();
		else if (cmd == 1)
			OnBnClickedPickStudio();
		else if (cmd == 2)
			OpenStudioCardTarget(labelCard ? 2 : 1);
		else if (cmd == 3)
			ClearStudioCard(labelCard);
		else if (cmd == 6)
			OpenListManager(LIST_STUDIO, (labelCard && !labelName.IsEmpty()) ? labelName : studio);
		return;
	}
	if (pWnd->GetSafeHwnd() == m_actorGrid.GetSafeHwnd())
	{
		int row = m_actorSel;
		if (point.x == -1 && point.y == -1)
		{
			CRect r;
			if (row < 0 || !m_actorGrid.GetTileRect(row, r)) return;
			point = r.CenterPoint();
			m_actorGrid.ClientToScreen(&point);
		}
		else
		{
			CPoint pt = point;
			m_actorGrid.ScreenToClient(&pt);
			row = m_actorGrid.HitTest(pt);
			if (row < 0) { ShowNewItemMenu(point); return; }   // 빈곳: 새 배우
			SelectActorRow(row);
		}
		CMenu menu;
		menu.CreatePopupMenu();
		// 체크한 배우 카드에서 오른쪽 클릭: 체크한 배우 전용 메뉴
		if (row >= 0 && row < static_cast<int>(m_actorRows.size()) && IsActorChecked(m_actorRows[row]))
		{
			const int checkedCount = static_cast<int>(CheckedActorIndices().size());
			CString merge;
			merge.Format(L"배우 병합(%d) - '%s' 기준", checkedCount, static_cast<LPCWSTR>(m_lib.actors[m_actorRows[row]].name));
			menu.AppendMenu(MF_STRING | (checkedCount >= 2 ? 0 : MF_GRAYED), ID_ACTOR_MERGECHECKED, merge);   // 2명 이상 체크했을 때만
			CString del;
			del.Format(L"배우 삭제(%d)\tDel", checkedCount);
			menu.AppendMenu(MF_STRING, ID_ACTOR_DELETECHECKED, del);
			AppendPluginMenu(menu, L"actor", CheckedActorIndices());   // [플러그인(n) ▸]
			menu.AppendMenu(MF_SEPARATOR);
			{
				const int none = NoVideoActorRows();
				CString nv;
				nv.Format(L"영상 없는 배우 체크(%d)", none);
				menu.AppendMenu(MF_STRING | (none > 0 ? 0 : MF_GRAYED), ID_ACTOR_CHECKNOVIDEO, nv);
			}
			menu.AppendMenu(MF_STRING, ID_ACTOR_UNCHECKALL, L"체크 모두 해제");
			DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);
			return;
		}
		menu.AppendMenu(MF_STRING, ID_ACTOR_SHOWVIDEOS, L"출연작 보기\tEnter");
		menu.AppendMenu(MF_STRING, ID_ACTOR_EDIT,       L"배우 정보 편집...\tF2");
		menu.AppendMenu(MF_STRING, ID_ACTOR_TEXTINFO,   L"텍스트로 정보 입력...");
		menu.AppendMenu(MF_STRING, ID_ACTOR_PASTEINFO,  L"웹페이지 내용 붙여넣기...");
		if (row >= 0 && row < static_cast<int>(m_actorRows.size()))
			AppendPluginMenu(menu, L"actor", std::vector<int>(1, m_actorRows[row]), 0, false);   // [플러그인 ▸] (배우 플러그인이 있을 때만)
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING, ID_ACTOR_MERGE,      L"다른 배우와 합치기...");
		menu.AppendMenu(MF_STRING, ID_ACTOR_DELETE,     L"배우 삭제\tDel");
		{
			const int none = NoVideoActorRows();
			CString nv;
			nv.Format(L"영상 없는 배우 체크(%d)", none);
			menu.AppendMenu(MF_SEPARATOR);
			menu.AppendMenu(MF_STRING | (none > 0 ? 0 : MF_GRAYED), ID_ACTOR_CHECKNOVIDEO, nv);
		}
		menu.SetDefaultItem(ID_ACTOR_SHOWVIDEOS);
		DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);
		return;
	}

	if (pWnd->GetSafeHwnd() == m_catGrid.GetSafeHwnd())
	{
		int row = m_listCat.GetNextItem(-1, LVNI_SELECTED);
		if (point.x == -1 && point.y == -1)
		{
			CRect r;
			if (row < 0 || !m_catGrid.GetTileRect(row, r)) return;
			point = r.CenterPoint();
			m_catGrid.ClientToScreen(&point);
		}
		else
		{
			CPoint pt = point;
			m_catGrid.ScreenToClient(&pt);
			row = m_catGrid.HitTest(pt);
			if (row < 0) { ShowNewItemMenu(point); return; }   // 빈곳: 새 제작사 / 레이블 / 태그
			m_catOwner.GridSetSel(row);
		}
		CMenu menu;
		menu.CreatePopupMenu();
		// 체크한 카드에서 오른쪽 클릭: 체크한 항목 전용 메뉴 (제작사 · 태그 · 컬렉션)
		if (ShowCatCheckedMenu(row, point))
			return;
		menu.AppendMenu(MF_STRING, ID_ACTOR_SHOWVIDEOS, L"영상 보기\tEnter");
		menu.AppendMenu(MF_STRING, ID_ACTOR_EDIT,       m_mode == MODE_COLLECTION ? L"편집 (제목 · 커버 · 메모)...\tF2" : L"편집...\tF2");
		if (m_mode == MODE_COLLECTION)
		{
			menu.AppendMenu(MF_SEPARATOR);
			menu.AppendMenu(MF_STRING, ID_COL_NEW, L"새 컬렉션 추가...");
			menu.AppendMenu(MF_STRING, ID_CAT_DELETE, L"컬렉션 삭제\tDel");
		}
		if (m_mode == MODE_TAG)
		{
			menu.AppendMenu(MF_SEPARATOR);
			menu.AppendMenu(MF_STRING, ID_CAT_MERGE, L"다른 태그와 병합...");
			menu.AppendMenu(MF_STRING, ID_CAT_DELETE, L"삭제");
		}
		if (m_mode == MODE_STUDIO && m_catSelKind == CAT_VALUE)
		{
			menu.AppendMenu(MF_SEPARATOR);
			menu.AppendMenu(MF_STRING, ID_STUDIO_MERGE, L"다른 제작사와 병합...");
		}
		menu.SetDefaultItem(ID_ACTOR_SHOWVIDEOS);
		DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);
		return;
	}

	if (pWnd->GetSafeHwnd() == m_listCat.GetSafeHwnd())
	{
		int row = m_listCat.GetNextItem(-1, LVNI_SELECTED);
		if (point.x == -1 && point.y == -1)
		{
			if (row < 0) return;
			CRect r;
			m_listCat.GetItemRect(row, &r, LVIR_LABEL);
			point = CPoint(r.left + 10, r.bottom);
			m_listCat.ClientToScreen(&point);
		}
		else
		{
			CPoint pt = point;
			m_listCat.ScreenToClient(&pt);
			row = m_listCat.HitTest(pt);
			if (row < 0) { ShowNewItemMenu(point); return; }
			m_listCat.SetItemState(row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
		}
		CMenu menu;
		menu.CreatePopupMenu();
		menu.AppendMenu(MF_STRING, ID_ACTOR_SHOWVIDEOS, L"영상 보기\tEnter");
		menu.AppendMenu(MF_STRING, ID_ACTOR_EDIT,       m_mode == MODE_COLLECTION ? L"편집 (제목 · 커버 · 메모)...\tF2" : L"편집...\tF2");
		if (m_mode == MODE_COLLECTION)
		{
			menu.AppendMenu(MF_SEPARATOR);
			menu.AppendMenu(MF_STRING, ID_COL_NEW, L"새 컬렉션 추가...");
			menu.AppendMenu(MF_STRING, ID_CAT_DELETE, L"컬렉션 삭제\tDel");
		}
		if (m_mode == MODE_TAG)
		{
			menu.AppendMenu(MF_SEPARATOR);
			menu.AppendMenu(MF_STRING, ID_CAT_MERGE, L"다른 태그와 병합...");
			menu.AppendMenu(MF_STRING, ID_CAT_DELETE, L"삭제");
		}
		if (m_mode == MODE_STUDIO && m_catSelKind == CAT_VALUE)
		{
			menu.AppendMenu(MF_SEPARATOR);
			menu.AppendMenu(MF_STRING, ID_STUDIO_MERGE, L"다른 제작사와 병합...");
		}
		menu.SetDefaultItem(ID_ACTOR_SHOWVIDEOS);
		DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);
		return;
	}

	const bool fromGrid = (pWnd->GetSafeHwnd() == m_grid.GetSafeHwnd());
	if (pWnd->GetSafeHwnd() != m_list.GetSafeHwnd() && !fromGrid)
	{
		CDialogEx::OnContextMenu(pWnd, point);
		return;
	}

	int row = -1;
	if (point.x == -1 && point.y == -1)   // 키보드(Shift+F10, 메뉴 키)
	{
		row = GetSelectedRow();
		if (row < 0) return;
		CRect r;
		if (fromGrid)
		{
			m_grid.GetTileRect(GridIdxOf(row), r);
			point = r.CenterPoint();
			m_grid.ClientToScreen(&point);
		}
		else
		{
			m_list.GetItemRect(row, &r, LVIR_LABEL);
			point = CPoint(r.left + 10, r.bottom);
			m_list.ClientToScreen(&point);
		}
	}
	else if (fromGrid)
	{
		CPoint pt = point;
		m_grid.ScreenToClient(&pt);
		if (VideoLabelActive())
		{
			const int hc = m_grid.GroupHeaderAt(pt);   // [레이블] 묶음 머리줄(레이블명)
			if (hc >= 0)
			{
				ShowLabelGroupMenu(hc, point);
				return;
			}
		}
		const int g = m_grid.HitTest(pt);   // 격자 칸
		if (g < 0) { ShowNewItemMenu(point); return; }   // 빈곳: 폴더 추가 등
		CRect card;
		const int z = m_grid.GetCardRect(g, card) ? PartZoneAt(g, card, pt) : -1;
		if (z >= 0)
			SelectViewRow(m_gridParts[g][z]);   // 합쳐 보기: 이미지 위 파트 칸 → 그 파트 메뉴
		else
			GridSetSel(g);
		row = GetSelectedRow();
		// 체크한 영상 카드에서 오른쪽 클릭: 체크한 영상 전용 메뉴
		if (IsVideoCardChecked(g))
		{
			CMenu menu;
			menu.CreatePopupMenu();
			CString del;
			del.Format(L"DB에서 삭제(%d) (파일 유지)\tDel", CheckedItemCount());
			menu.AppendMenu(MF_STRING, ID_VIDEO_DELETECHECKED, del);
			CString prev;
			prev.Format(L"미리보기 만들기(%d)", CheckedItemCount());
			menu.AppendMenu(MF_STRING, ID_VIDEO_MAKEPREVIEWCHECKED, prev);
			CString chk;
			chk.Format(L"영상 검사(%d)", CheckedItemCount());
			menu.AppendMenu(MF_STRING, ID_VIDEO_CHECKCHECKED, chk);
			{
				CString clr;
				clr.Format(L"재생 기록 지우기(%d)", CheckedItemCount());
				menu.AppendMenu(MF_STRING, ID_VIDEO_CLEARPLAYCHECKED, clr);
			}
			{
				std::vector<int> checkedItems;
				for (size_t i = 0; i < m_lib.items.size(); ++i)
					if (IsItemChecked(static_cast<int>(i)))
						checkedItems.push_back(static_cast<int>(i));
				AppendPluginMenu(menu, L"video", checkedItems, 0, false);   // [플러그인(n) ▸]
			}
			menu.AppendMenu(MF_SEPARATOR);
			menu.AppendMenu(MF_STRING, ID_VIDEO_UNCHECKALL, L"체크 모두 해제");
			DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);
			return;
		}
	}
	else
	{
		CPoint pt = point;
		m_list.ScreenToClient(&pt);
		row = m_list.HitTest(pt);
		if (row < 0) { if (VideoListActive()) ShowNewItemMenu(point); return; }   // [리스트] 빈 곳: 전체 체크 등
		m_list.SetItemState(row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
	}
	// [리스트]에서 체크한 영상 줄 오른쪽 클릭: 체크한 영상 전용 메뉴 (격자 카드와 같음)
	if (!fromGrid && row >= 0 && row < static_cast<int>(m_view.size()) && IsItemChecked(m_view[row]))
	{
		CMenu menu;
		menu.CreatePopupMenu();
		CString del;
		del.Format(L"DB에서 삭제(%d) (파일 유지)\tDel", CheckedItemCount());
		menu.AppendMenu(MF_STRING, ID_VIDEO_DELETECHECKED, del);
		CString prev;
		prev.Format(L"미리보기 만들기(%d)", CheckedItemCount());
		menu.AppendMenu(MF_STRING, ID_VIDEO_MAKEPREVIEWCHECKED, prev);
		CString chk;
		chk.Format(L"영상 검사(%d)", CheckedItemCount());
		menu.AppendMenu(MF_STRING, ID_VIDEO_CHECKCHECKED, chk);
		{
			CString clr;
			clr.Format(L"재생 기록 지우기(%d)", CheckedItemCount());
			menu.AppendMenu(MF_STRING, ID_VIDEO_CLEARPLAYCHECKED, clr);
		}
		{
			std::vector<int> checkedItems;
			for (size_t i = 0; i < m_lib.items.size(); ++i)
				if (IsItemChecked(static_cast<int>(i)))
					checkedItems.push_back(static_cast<int>(i));
			AppendPluginMenu(menu, L"video", checkedItems, 0, false);   // [플러그인(n) ▸]
		}
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING, ID_VIDEO_UNCHECKALL, L"체크 모두 해제");
		DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);
		return;
	}

	ShowVideoContextMenu(row, point);
}

void CRuliTissueDlg::ShowVideoContextMenu(int row, CPoint point)
{
	// 연결 해제된 이동식 디스크의 영상: [DB에서 삭제] 말고는 비활성
	const UINT ro = IsItemOffline((row >= 0 && row < static_cast<int>(m_view.size())) ? m_view[row] : -1) ? MF_GRAYED : 0;
	CMenu menu;
	menu.CreatePopupMenu();
	// 묶음: [재생 · 새로고침 · 탐색기] | [정보 입력] | [스크린샷 · 미리보기] | [컬렉션] | [DB에서 삭제]
	if (BuiltinPlayerEnabled() && CMpvPlayer::DllExists())
	{
		menu.AppendMenu(MF_STRING | ro, IDC_BTN_OPENDEFAULT, L"재생 (내장 플레이어)\t더블클릭");
		menu.AppendMenu(MF_STRING | ro, ID_VIDEO_PLAY_EXTERNAL, L"외부 플레이어로 재생");
	}
	else
		menu.AppendMenu(MF_STRING | ro, IDC_BTN_OPENDEFAULT, L"재생 (기본 플레이어)\t더블클릭");
	{
		const int pi = (row >= 0 && row < static_cast<int>(m_view.size())) ? m_view[row] : -1;
		const bool hasPlay = (pi >= 0 && (m_lib.items[pi].playCount > 0 || !m_lib.items[pi].lastPlayed.IsEmpty()));
		menu.AppendMenu(MF_STRING | ro | (hasPlay ? 0 : MF_GRAYED), ID_VIDEO_CLEARPLAY, L"재생 기록 지우기");
	}
	menu.AppendMenu(MF_STRING | ro, ID_VIDEO_REFRESHITEM, L"이 영상 새로고침");      // 이미지 · 해상도 · 크기 · 스크린샷 다시 읽기
	menu.AppendMenu(MF_STRING | ro, IDC_BTN_EXPLORER,    L"탐색기에서 보기");
	menu.AppendMenu(MF_SEPARATOR);
	menu.AppendMenu(MF_STRING | ro, ID_VIDEO_TEXTINFO,   L"텍스트로 정보 입력...");
	menu.AppendMenu(MF_STRING | ro, ID_VIDEO_PASTEINFO,  L"웹페이지 내용 붙여넣기...");
	menu.AppendMenu(MF_SEPARATOR);
	menu.AppendMenu(MF_STRING | ro, ID_VIDEO_SCREENSHOT, L"스크린샷 추출...");   // 추출 중이면 대기열에
	menu.AppendMenu(MF_STRING | ro, ID_VIDEO_COVERPICK, L"커버 만들기...");      // 장면을 골라 커버 · 스크린샷으로
	{
		// 미리보기 영상 (이미 있으면 "다시 만들기")
		const int ci = (row >= 0 && row < static_cast<int>(m_view.size())) ? m_view[row] : -1;
		// 분할 영상은 모든 파트에 미리보기가 있을 때만 "다시 만들기" (하나라도 없으면 없는 파트만 만듦)
		bool has = (ci >= 0);
		for (int p : SplitPartItems(ci))
			if (!::PathFileExistsW(PreviewFileOf(p)))
				has = false;
		menu.AppendMenu(MF_STRING | ro, ID_VIDEO_MAKEPREVIEW, has ? L"미리보기 다시 만들기" : L"미리보기 만들기");
	}
	menu.AppendMenu(MF_STRING | ro, ID_VIDEO_CHECK, L"영상 검사");   // 영상 검사 창 목록에 추가 (분할 영상은 모든 파트)
	if (row >= 0 && row < static_cast<int>(m_view.size()))
		AppendPluginMenu(menu, L"video", std::vector<int>(1, m_view[row]), ro, false);   // [플러그인 ▸] (영상 플러그인이 있을 때만)
	menu.AppendMenu(MF_SEPARATOR);
	{
		// [컬렉션에 추가 ▸]: 컬렉션 목록 (이미 들어 있으면 체크 · 누르면 뺌) + [새 컬렉션...]
		m_ctxVideoItem = (row >= 0 && row < static_cast<int>(m_view.size())) ? m_view[row] : -1;
		m_ctxCollections.clear();
		CMenu sub;
		sub.CreatePopupMenu();
		std::vector<int> order;
		for (size_t i = 0; i < m_lib.collectionInfos.size(); ++i)
			order.push_back(static_cast<int>(i));
		std::sort(order.begin(), order.end(), [this](int a, int b)
		{
			return ::StrCmpLogicalW(m_lib.collectionInfos[a].name, m_lib.collectionInfos[b].name) < 0;
		});
		for (int ci : order)
		{
			if (m_ctxCollections.size() >= static_cast<size_t>(ID_COL_ADD_LAST - ID_COL_ADD_FIRST + 1))
				break;
			const CString& cn = m_lib.collectionInfos[ci].name;
			const bool in = (m_ctxVideoItem >= 0) && m_lib.InCollection(m_lib.items[m_ctxVideoItem], cn);
			sub.AppendMenu(MF_STRING | (in ? MF_CHECKED : 0), ID_COL_ADD_FIRST + static_cast<UINT>(m_ctxCollections.size()), cn);
			m_ctxCollections.push_back(cn);
		}
		if (!m_ctxCollections.empty())
			sub.AppendMenu(MF_SEPARATOR);
		sub.AppendMenu(MF_STRING, ID_COL_ADD_NEW, L"새 컬렉션 만들어 추가...");
		menu.AppendMenu(MF_POPUP | ro, reinterpret_cast<UINT_PTR>(sub.Detach()), L"컬렉션에 추가");
		if (m_mode == MODE_COLLECTION && !m_drill.IsEmpty() && m_catKind == CAT_VALUE)
			menu.AppendMenu(MF_STRING | ro, ID_COL_REMOVE, L"이 컬렉션에서 빼기 ('" + m_catValue + L"')");
	}
	menu.AppendMenu(MF_SEPARATOR);
	menu.AppendMenu(MF_STRING, IDC_BTN_DELETE,      L"DB에서 삭제 (파일 유지)\tDel");
	if (!ro)
		menu.SetDefaultItem(IDC_BTN_OPENDEFAULT);
	DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);
}

// ---------------------------------------------------------------------------
// 격자 빈곳 오른쪽 클릭 → 새 항목

void CRuliTissueDlg::ShowNewItemMenu(CPoint screenPt)
{
	CMenu menu;
	menu.CreatePopupMenu();
	switch (m_mode)
	{
	case MODE_ACTOR:
		if (m_drill.IsEmpty())
		{
			menu.AppendMenu(MF_STRING, ID_NEW_ACTOR, L"새 배우 추가...");
		}
		else
			menu.AppendMenu(MF_STRING, IDC_BTN_ADDFOLDER, L"폴더 관리...");   // 출연작 화면
		break;
	case MODE_STUDIO:
		if (m_drill.IsEmpty())
		{
			menu.AppendMenu(MF_STRING, ID_NEW_STUDIO, L"새 제작사 추가...");   // 레이블은 품번 관리(품번 DB)의 레이블 칸
		}
		else
			menu.AppendMenu(MF_STRING, IDC_BTN_ADDFOLDER, L"폴더 관리...");
		break;
	case MODE_TAG:
		if (m_drill.IsEmpty())
		{
			menu.AppendMenu(MF_STRING, ID_NEW_TAG, L"새 태그 추가...");
		}
		else
			menu.AppendMenu(MF_STRING, IDC_BTN_ADDFOLDER, L"폴더 관리...");
		break;
	case MODE_COLLECTION:
		if (m_drill.IsEmpty())
			menu.AppendMenu(MF_STRING, ID_COL_NEW, L"새 컬렉션 추가...");
		// 컬렉션 영상 화면: 영상은 영상 카드 오른쪽 클릭 [컬렉션에 추가] 로 (여기는 전체 체크 · 체크 해제만)
		break;
	default:   // 영상: 영상은 폴더 스캔으로 추가
		menu.AppendMenu(MF_STRING, IDC_BTN_ADDFOLDER, L"폴더 관리...");
		menu.AppendMenu(MF_STRING, IDC_BTN_REFRESH,   L"새로고침\tF5");
		break;
	}
	// [전체 체크]: 지금 보이는 카드 모두 (배우 격자 / 제작사 · 태그 · 컬렉션 카드 목록 / 영상 격자 - 지금 페이지)
	if (const int all = CheckAllCount())
	{
		CString t;
		t.Format(L"전체 체크(%d)\tCtrl+A", all);
		if (menu.GetMenuItemCount() > 0)
			menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING, ID_CHECK_ALL, t);
	}
	// 배우 격자: 영상 없는 배우 체크 (지금 보이는 배우 중 출연 0편)
	if (IsActorGridMode() && !ActorTreemapActive())
	{
		const int none = NoVideoActorRows();
		CString t;
		t.Format(L"영상 없는 배우 체크(%d)", none);
		if (menu.GetMenuItemCount() > 0 && !CheckAllCount())
			menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING | (none > 0 ? 0 : MF_GRAYED), ID_ACTOR_CHECKNOVIDEO, t);
	}
	// 체크한 카드가 있으면: 체크 모두 해제 (배우 격자 / 제작사 · 태그 · 컬렉션 카드 목록 / 영상 격자)
	if (IsActorGridMode())
	{
		const size_t checked = CheckedActorIndices().size();
		if (checked > 0)
		{
			CString t;
			t.Format(L"체크 모두 해제(%d)", static_cast<int>(checked));
			menu.AppendMenu(MF_STRING, ID_ACTOR_UNCHECKALL, t);
		}
	}
	else if (CatChecksEnabled())
	{
		const size_t checked = CheckedCatRows().size();
		if (checked > 0)
		{
			CString t;
			t.Format(L"체크 모두 해제(%d)", static_cast<int>(checked));
			menu.AppendMenu(MF_STRING, ID_CAT_UNCHECKALL, t);
		}
	}
	else if (!IsActorGridMode() && !IsCategoryListMode() && !m_videoChecked.empty())
	{
		CString t;
		t.Format(L"영상 체크 모두 해제(%d)", CheckedItemCount());
		menu.AppendMenu(MF_STRING, ID_VIDEO_UNCHECKALL, t);
	}
	if (menu.GetMenuItemCount() <= 0)
		return;   // 보여 줄 항목 없음 (빈 컬렉션 영상 화면)
	DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, screenPt.x, screenPt.y, this);
}

bool CRuliTissueDlg::AskNewName(const CString& caption, const CString& prompt, CString& name)
{
	CInputDlg dlg(CString(), this, caption, prompt);
	if (dlg.DoModal() != IDOK)
		return false;
	name = dlg.m_value;
	name.Trim();
	CVideoLibrary::RemoveListCommas(name);   // 구분 쉼표는 이름에 쓸 수 없음
	name.Trim();
	return !name.IsEmpty();
}

// ---------------------------------------------------------------------------
// 컬렉션 탭: 컬렉션 만들기 · 이름 변경 · 즐겨찾기, 영상 오른쪽 클릭 [컬렉션에 추가 ▸] / [이 컬렉션에서 빼기]

BEGIN_MESSAGE_MAP(CCollectionInfoPanel, CWnd)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_LBUTTONDBLCLK()
END_MESSAGE_MAP()

BOOL CCollectionInfoPanel::Create(CWnd* parent, UINT id)
{
	const CString cls = AfxRegisterWndClass(CS_DBLCLKS, ::LoadCursor(nullptr, IDC_ARROW), nullptr, nullptr);
	return CWnd::Create(cls, L"", WS_CHILD, CRect(0, 0, 10, 10), parent, id);
}

void CCollectionInfoPanel::SetSubItems(const CString& caption, const std::vector<SubItem>& items, COLORREF tileBack)
{
	m_subCaption = caption;
	m_subs = items;
	m_tileBack = tileBack;
	m_subRects.clear();
	if (GetSafeHwnd())
		Invalidate(FALSE);
}

void CCollectionInfoPanel::SetInfo(const CString& title, const CString& subLine, const CString& memo, bool favorite)
{
	m_title = title;
	m_subLine = subLine;
	m_memo = memo;
	m_memo.Replace(L"\r\n", L"\n");
	m_memo.Replace(L"\n", L"\r\n");
	m_fav = favorite;
	if (GetSafeHwnd())
		Invalidate(FALSE);
}

void CCollectionInfoPanel::EnsureFont()
{
	if (m_bigFont.GetSafeHandle() || !GetParent())
		return;
	LOGFONT lf = {};
	if (CFont* f = GetParent()->GetFont())
		f->GetLogFont(&lf);
	lf.lfHeight = lf.lfHeight * 17 / 10;   // 이름: 기본 글꼴의 1.7배 굵게 (배우 정보 이름처럼)
	lf.lfWeight = FW_BOLD;
	m_bigFont.CreateFontIndirect(&lf);
}

int CCollectionInfoPanel::Layout(CDC* dc, int width, CRect* titleRc, CRect* countRc, CRect* memoRc, CRect* capRc)
{
	EnsureFont();
	const int pad = 4;
	int y = pad;
	CFont* old = dc->SelectObject(&m_bigFont);
	const int titleH = dc->GetTextExtent(L"Ag가").cy;
	if (titleRc) titleRc->SetRect(0, y, width, y + titleH);
	y += titleH + pad;
	dc->SelectObject(GetParent()->GetFont());
	const int lineH = dc->GetTextExtent(L"Ag가").cy;
	if (countRc) countRc->SetRect(0, y, width, y + lineH);
	y += lineH + pad * 2;
	if (!m_memo.IsEmpty())
	{
		CRect mr(0, y, (std::max)(1, width), y);
		TextFB::DrawFmt(dc, m_memo, &mr, DT_LEFT | DT_WORDBREAK | DT_EDITCONTROL | DT_NOPREFIX | DT_CALCRECT);
		mr.right = width;
		if (memoRc) *memoRc = mr;
		y = mr.bottom + pad;
	}
	else if (memoRc)
		memoRc->SetRectEmpty();
	// 하위 레이블 칸: "레이블" 글자 + 이미지(16:9) 아래 이름, 폭이 넘치면 다음 줄
	m_subRects.clear();
	if (capRc)
		capRc->SetRectEmpty();
	if (!m_subs.empty())
	{
		y += pad;
		if (capRc) capRc->SetRect(0, y, width, y + lineH);
		y += lineH + pad;
		auto tileWOf = [&](int ih) { return (std::max)(ih * 16 / 9, lineH * 4) + pad * 2; };
		auto tileHOf = [&](int ih) { return pad + ih + pad + lineH + pad; };
		auto rowsFor = [&](int tw)
		{
			int x = 0, rows = 1;
			for (size_t i = 0; i < m_subs.size(); ++i)
			{
				if (x > 0 && x + tw > width) { ++rows; x = 0; }
				x += tw + pad;
			}
			return rows;
		};
		const int defImgH = lineH * 5 / 2;
		int imgH = defImgH;
		if (m_fitH > 0)
		{
			// 칸 아래 끝을 왼쪽 커버 · 로고 아래 끝(m_fitH)에 맞춤: 남은 높이만큼 칸을 키움 (줄이 늘면 줄 수로 나눔)
			const int avail = m_fitH - y;
			auto total = [&](int ih) { const int rows = rowsFor(tileWOf(ih)); return rows * tileHOf(ih) + (rows - 1) * pad; };
			int ih = (std::max)(defImgH, avail - (pad * 3 + lineH));
			while (ih > defImgH && total(ih) > avail)
				--ih;
			imgH = ih;
		}
		const int tileW = tileWOf(imgH);
		const int tileH = tileHOf(imgH);
		int x = 0;
		for (size_t i = 0; i < m_subs.size(); ++i)
		{
			if (x > 0 && x + tileW > width)
			{
				x = 0;
				y += tileH + pad;
			}
			m_subRects.push_back(CRect(x, y, x + tileW, y + tileH));
			x += tileW + pad;
		}
		y += tileH + (m_fitH > 0 ? 0 : pad);
	}
	dc->SelectObject(old);
	return y;
}

int CCollectionInfoPanel::CalcHeight(int width)
{
	if (!GetSafeHwnd())
		return 0;
	CClientDC dc(this);
	return Layout(&dc, width, nullptr, nullptr, nullptr);
}

void CCollectionInfoPanel::OnPaint()
{
	CPaintDC pdc(this);
	CRect client;
	GetClientRect(&client);
	CDC mem;
	mem.CreateCompatibleDC(&pdc);
	CBitmap bmp;
	bmp.CreateCompatibleBitmap(&pdc, (std::max)(1, client.Width()), (std::max)(1, client.Height()));
	CBitmap* oldBmp = mem.SelectObject(&bmp);
	mem.FillSolidRect(&client, m_back);
	mem.SetBkMode(TRANSPARENT);
	CRect tr, cr, mr, capr;
	Layout(&mem, client.Width(), &tr, &cr, &mr, &capr);
	CFont* old = mem.SelectObject(&m_bigFont);
	int x = 0;
	if (m_fav)
	{
		// 즐겨찾기: 제목 앞 빨간 하트
		const int hs = tr.Height() * 7 / 10;
		VectorIcon::Heart(&mem, CRect(0, tr.top + (tr.Height() - hs) / 2, hs, tr.top + (tr.Height() + hs) / 2), RGB(0xF2, 0x5C, 0x54), 1.0);
		x = hs + 6;
	}
	mem.SetTextColor(m_text);
	TextFB::Draw(&mem, m_title, CRect(x, tr.top, tr.right, tr.bottom), DT_LEFT, true);
	mem.SelectObject(GetParent()->GetFont());
	mem.SetTextColor(m_sub);
	TextFB::DrawFmt(&mem, m_subLine, &cr, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
	if (!mr.IsRectEmpty())
	{
		mem.SetTextColor(m_text);
		CRect r = mr;
		r.bottom = (std::min)(r.bottom, client.bottom);
		TextFB::DrawFmt(&mem, m_memo, &r, DT_LEFT | DT_WORDBREAK | DT_EDITCONTROL | DT_NOPREFIX | DT_END_ELLIPSIS);
	}
	if (!m_subs.empty())
	{
		mem.SetTextColor(m_sub);
		TextFB::DrawFmt(&mem, m_subCaption, &capr, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
		for (size_t i = 0; i < m_subs.size() && i < m_subRects.size(); ++i)
		{
			const CRect tile = m_subRects[i];
			if (tile.top >= client.bottom)
				break;
			{
				const COLORREF tb = (m_subs[i].back != CLR_INVALID) ? m_subs[i].back : m_tileBack;   // 제작사 칸: 레벨 색
				CBrush br(tb);
				CPen pen(PS_SOLID, 1, tb);
				CBrush* ob = mem.SelectObject(&br);
				CPen* op = mem.SelectObject(&pen);
				mem.RoundRect(tile, CPoint(8, 8));
				mem.SelectObject(ob);
				mem.SelectObject(op);
			}
			const int lineH = mem.GetTextExtent(L"Ag가").cy;
			const CRect area(tile.left + 4, tile.top + 4, tile.right - 4, tile.bottom - 4 - lineH - 4);   // 칸이 커지면 로고도 같이
			Gdiplus::Bitmap* img = m_subs[i].img;
			if (img && img->GetWidth() > 0 && img->GetHeight() > 0 && area.Width() > 0 && area.Height() > 0)
			{
				const double lw = img->GetWidth(), lh = img->GetHeight();
				const double scale = (std::min)(area.Width() / lw, area.Height() / lh);
				const int w = (std::max)(1, static_cast<int>(lw * scale));
				const int h = (std::max)(1, static_cast<int>(lh * scale));
				Gdiplus::Graphics g(mem.GetSafeHdc());
				g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
				g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
				g.DrawImage(img, area.left + (area.Width() - w) / 2, area.top + (area.Height() - h) / 2, w, h);
			}
			else
				VectorIcon::Camera(&mem, area, RGB(255, 255, 255), 0.6);   // 이미지 없는 레이블: 카메라 아이콘
			mem.SetTextColor(m_text);
			TextFB::Draw(&mem, m_subs[i].name, CRect(tile.left + 4, tile.bottom - 4 - lineH, tile.right - 4, tile.bottom - 4), DT_CENTER, true);
		}
	}
	mem.SelectObject(old);
	pdc.BitBlt(0, 0, client.Width(), client.Height(), &mem, 0, 0, SRCCOPY);
	mem.SelectObject(oldBmp);
}

void CCollectionInfoPanel::OnLButtonDblClk(UINT /*nFlags*/, CPoint point)
{
	for (size_t i = 0; i < m_subRects.size(); ++i)
		if (m_subRects[i].PtInRect(point))
		{
			if (m_onSubDblClick)
				m_onSubDblClick(static_cast<int>(i));   // 레이블 칸 → 그 레이블 영상
			return;
		}
	if (m_onDblClick)
		m_onDblClick();
}

// ---------------------------------------------------------------------------
// 종료 / 키 처리

void CRuliTissueDlg::OnOK()
{
	// Enter 키: 목록에서는 기본 플레이어로 재생, 그 외에는 무시 (대화상자가 닫히지 않도록)
	CWnd* focus = GetFocus();
	if (focus && focus->GetSafeHwnd() == m_actorGrid.GetSafeHwnd())
	{
		if (m_actorSel >= 0)
			DrillIntoActor(m_actorSel);
		return;
	}
	if (focus && (focus->GetSafeHwnd() == m_listCat.GetSafeHwnd() || focus->GetSafeHwnd() == m_catGrid.GetSafeHwnd()))
	{
		DrillIntoCategory(m_listCat.GetNextItem(-1, LVNI_SELECTED));
		return;
	}
	if (focus && (focus->GetSafeHwnd() == m_list.GetSafeHwnd() || focus->GetSafeHwnd() == m_grid.GetSafeHwnd()))
		OnBnClickedOpenDefault();
	else if (focus && (focus->GetSafeHwnd() == m_editTags.GetSafeHwnd() ||
	                   focus->GetSafeHwnd() == m_tagChips.m_edit.GetSafeHwnd() ||
	                   focus->GetSafeHwnd() == m_actorChips.m_edit.GetSafeHwnd() ||
	                   focus->GetSafeHwnd() == m_studioChips.m_edit.GetSafeHwnd() ||
	                   focus->GetSafeHwnd() == m_labelChips.m_edit.GetSafeHwnd() ||
	                   focus->GetSafeHwnd() == m_seriesChips.m_edit.GetSafeHwnd() ||
	                   focus->GetSafeHwnd() == m_editTitle.GetSafeHwnd() ||
	                   focus->GetSafeHwnd() == m_editCode.GetSafeHwnd() ||
	                   focus->GetSafeHwnd() == m_editSeries.GetSafeHwnd() ||
	                   focus->GetSafeHwnd() == m_editActors.GetSafeHwnd() ||
	                   focus->GetSafeHwnd() == m_editVAliases.GetSafeHwnd() ||
	                   focus->GetSafeHwnd() == m_editStudio.GetSafeHwnd()))
		CommitDetails();
}

void CRuliTissueDlg::OnCancel()
{
	// ESC 키로 닫히지 않도록 무시. 종료는 OnClose 에서 처리.
}

// ---------------------------------------------------------------------------
// 배경색 (#202B33)

void CRuliTissueDlg::SetNameRich(bool on)
{
	if (!m_staticName.GetSafeHwnd())
		return;
	if (on == m_nameRich)
	{
		if (on)
			m_staticName.Invalidate();
		return;
	}
	m_nameRich = on;
	// 직접 그리기(SS_OWNERDRAW) ↔ 일반 왼쪽 정렬 글자(SS_LEFT)
	m_staticName.ModifyStyle(SS_TYPEMASK, on ? SS_OWNERDRAW : SS_LEFT);
	m_staticName.Invalidate();
}

void CRuliTissueDlg::OnClose()
{
	CommitDetails();
	m_lib.Save();
	// 종료할 때 작업 DB 를 원본(library.vmdb)에 반영하고 작업 DB 삭제
	if (!m_lib.DbBroken())
	{
		if (m_lib.ApplyWorkDb())
			CVideoLibrary::DiscardWorkDb();
		else if (AfxMessageBox(L"DB 에 반영하지 못했습니다 (파일이 사용 중이거나 쓰기 권한 없음).\n"
			L"그래도 종료할까요? (변경 내용은 library.work.vmdb 에 남아 있어 다음 실행 때 반영할 수 있습니다)",
			MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
			return;
	}
	// 종료할 때 이미지 캐시 → 이미지 DB(images.vmdb) 하나로 묶고, 성공했을 때만 캐시 삭제
	bool imagesSaved = false;
	{
		CWaitCursor wait;
		SetDlgItemText(IDC_STATIC_STATUS, L"이미지 DB 저장 중...");
		CString err;
		imagesSaved = CVideoLibrary::SaveImageDb(&err) >= 0;
		if (!imagesSaved && AfxMessageBox(L"이미지 DB 를 저장하지 못했습니다.\n" + err +
			L"\n\n이미지 캐시는 지우지 않고 남겨 두며, 다음 실행 때 다시 합칩니다.\n그래도 종료할까요?",
			MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
			return;
	}
	// 이동식 디스크 영상의 커버 캐시 → 커버 DB(covers.vmdb), 성공했을 때만 캐시 삭제
	StopCoverThreads();   // 캐시에 쓰는 중인 커버가 없게
	bool coversSaved = false;
	{
		CWaitCursor wait;
		CString err;
		coversSaved = m_lib.SaveCoverDb(&err) >= 0;
		if (!coversSaved && AfxMessageBox(L"커버 DB 를 저장하지 못했습니다.\n" + err +
			L"\n\n커버 캐시는 지우지 않고 남겨 둡니다.\n그래도 종료할까요?",
			MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
			return;
	}
	SaveWindowPlacement();
	m_preview.Clear();
	if (imagesSaved)
		CVideoLibrary::ClearImageCache();
	if (coversSaved)
		CVideoLibrary::ClearCoverCache();
	EndDialog(IDCANCEL);
}

// ---------------------------------------------------------------------------
// 영상 상세 정보: 태그 아래 출연 배우 카드

// ---------------------------------------------------------------------------
// 미리보기 영상 (ffmpeg)

void CRuliTissueDlg::UpdateGridPartOverlay()
{
	// [격자] · [패키지] 에서 분할 영상을 합친 카드의 미리보기가 재생 중이고 마우스가 그 이미지 위: 재생 창 위에 파트 칸 ([월 모드] 와 같은 그림)
	//  재생 창(격자 자식)은 카드 그림을 가리므로 겹친 투명 글자 창에 그림 - 격자 밖으로 나간 부분은 잘라서 보임
	int g = -1;
	CRect show;
	if (m_pPrevPlayer->IsPlaying() && m_pPrevPlayer->IsWindowVisible() && !VideoWallActive() && !VideoPortraitActive() && !m_pkgPreviewOn
		&& m_grid.GetSafeHwnd() && m_grid.IsWindowVisible() && !IsIconic())
	{
		const int hot = m_grid.HotRow();
		CRect card;
		const bool split = hot >= 0 && m_gridParts.find(hot) != m_gridParts.end();
		const bool wantCheck = hot >= 0 && (IsVideoCardChecked(hot) || m_grid.HotPart() == kVideoCheckPart);   // 미리보기가 가린 체크 칸 (그림과 같은 조건)
		if (hot >= 0 && m_grid.HotZone() == 1 && (split || wantCheck) && m_grid.GetCardRect(hot, card))
		{
			CRect a(card.left, card.top, card.right, VideoImageCardActive() ? card.bottom : card.top + m_vcardImgH);   // 이미지 영역 (PreviewItemAt 과 같음)
			m_grid.ClientToScreen(&a);
			CRect gc;
			m_grid.GetClientRect(&gc);
			m_grid.ClientToScreen(&gc);
			// 마우스가 kGridPartIdleMs 동안 멈춰 있으면 숨김 (영상만 보이게) - 다시 움직이면 바로 보임
			CPoint cur;
			::GetCursorPos(&cur);
			const ULONGLONG now = ::GetTickCount64();
			if (cur != m_gridPartMouse)
			{
				m_gridPartMouse = cur;
				m_gridPartMoveTick = now;
			}
			const bool idle = (now - m_gridPartMoveTick >= kGridPartIdleMs);
			m_gridPartShowZones = split && !idle;
			m_gridPartShowCheck = wantCheck;   // 체크 칸은 마우스가 멈춰도 보임
			if ((m_gridPartShowZones || m_gridPartShowCheck) && a == m_hoverAnchor && show.IntersectRect(a, gc))
			{
				g = hot;
				m_gridPartCard = a;
				m_gridPartCard.OffsetRect(-show.left, -show.top);
			}
		}
	}
	if (g < 0)
	{
		m_gridPartG = -1;
		m_gridPartSig = 0;
		if (m_gridPartOverlay.GetSafeHwnd() && m_gridPartOverlay.IsWindowVisible())
			m_gridPartOverlay.HideOverlay();
		return;
	}
	m_gridPartG = g;
	m_gridPartOverlay.ShowOver(this, show);   // 자리 · 크기가 바뀌었거나 새로 보일 때 다시 그림
	size_t sig = 1469598103934665603ULL;
	auto mix = [&sig](size_t v) { sig = (sig ^ v) * 1099511628211ULL; };
	mix(static_cast<size_t>(g + 1));
	mix(static_cast<size_t>(m_grid.HotPart() + 1));
	mix(static_cast<size_t>(GetSelectedRow() + 1));
	mix(static_cast<size_t>(m_gridPartCard.left + 100000));
	mix(static_cast<size_t>(m_gridPartCard.top + 100000));
	mix(static_cast<size_t>(show.Width()) * 65536 + static_cast<size_t>(show.Height()));
	mix(static_cast<size_t>(m_gridPartShowZones ? 1 : 0) + (m_gridPartShowCheck ? 2 : 0) + (IsVideoCardChecked(g) ? 4 : 0));
	if (sig != m_gridPartSig)
	{
		m_gridPartSig = sig;
		m_gridPartOverlay.Invalidate(FALSE);
	}
}

bool CRuliTissueDlg::CountHoverAllowed() const
{
	if (m_treeCardDraw)
		return false;   // 제작사 [계층] 노드로 카드를 그리는 중
	GUITHREADINFO gti = { sizeof(gti) };
	const bool inMenu = ::GetGUIThreadInfo(::GetCurrentThreadId(), &gti) && (gti.flags & (GUI_INMENUMODE | GUI_POPUPMENUMODE));
	return !inMenu && ::GetForegroundWindow() == GetSafeHwnd();
}

void CRuliTissueDlg::HotCountBack(CDC* dc, CVideoGrid& grid, int left, int width, int y, int lineH, int pad)
{
	// 카드 아래 집계(아이콘 + 숫자) 한 묶음: 마우스가 그 자리에 있으면 둥근 사각형 배경 (목록 마우스 오버 색)
	//  [패키지] 팝업 카드를 그리는 중이면 팝업 기준 (마우스 좌표 · 영역)
	CWnd* host = m_popupHomeHost ? m_homeView.PopupWindow() : (m_popupCardDraw ? static_cast<CWnd*>(&m_pkgPopup) : static_cast<CWnd*>(&grid));   // 홈 패키지 팝업 카드는 그 팝업 기준
	if (!host || !host->GetSafeHwnd() || !host->IsWindowVisible() || !CountHoverAllowed())
		return;
	if (lineH < 0) lineH = m_cardLine;
	if (pad < 0) pad = m_cardPad;
	const CRect hb(left - DX(3), y - pad / 2, left + width + DX(3), y + lineH + pad / 2);
	CPoint pt;
	::GetCursorPos(&pt);
	host->ScreenToClient(&pt);
	CRect gc;
	host->GetClientRect(&gc);
	if (!gc.PtInRect(pt) || !hb.PtInRect(pt))
		return;
	CBrush br(TCOL(TC_HILITE));
	CPen pen(PS_SOLID, 1, TCOL(TC_HILITE));
	CBrush* ob = dc->SelectObject(&br);
	CPen* op = dc->SelectObject(&pen);
	dc->RoundRect(hb, CPoint(DX(3), DX(3)));
	dc->SelectObject(ob);
	dc->SelectObject(op);
}

void CRuliTissueDlg::CheckCountHover()
{
	// 카드 아래 집계 줄 배경 강조: 마우스가 움직이면 그 카드(와 이전 카드)의 아래 줄만 다시 그림 (영상 · 배우 · 제작사 / 태그 / 컬렉션 격자)
	CPoint cur;
	::GetCursorPos(&cur);
	HWND hotGrid = nullptr;
	CRect band;
	if (CountHoverAllowed())
	{
		CVideoGrid* grids[] = { &m_grid, &m_actorGrid, &m_catGrid };
		for (CVideoGrid* gp : grids)
		{
			if (!gp->GetSafeHwnd() || !gp->IsWindowVisible())
				continue;
			CRect gr;
			gp->GetWindowRect(&gr);
			if (!gr.PtInRect(cur))
				continue;
			CPoint pt = cur;
			gp->ScreenToClient(&pt);
			const int g = gp->HitTest(pt);
			CRect card;
			if (g >= 0 && gp->GetCardRect(g, card))
			{
				hotGrid = gp->GetSafeHwnd();
				band = CRect(card.left, card.bottom - (m_cardPad * 2 + m_cardLine + DX(4)), card.right, card.bottom);   // 아래 집계 줄
			}
			break;
		}
	}
	const bool inBand = hotGrid && [&]() { CPoint pt = cur; ::ScreenToClient(hotGrid, &pt); return band.PtInRect(pt) != FALSE; }();
	// 이전 줄 (다른 카드로 갔거나 줄을 벗어남) 지우기
	if (m_countHotGrid && (m_countHotGrid != hotGrid || m_countHotBand != band || !inBand))
	{
		if (::IsWindow(m_countHotGrid))
			::InvalidateRect(m_countHotGrid, &m_countHotBand, FALSE);
		m_countHotGrid = nullptr;
		m_countHotBand.SetRectEmpty();
	}
	if (inBand)
	{
		// 줄 안에서 움직이면 다시 그림 (묶음 사이를 옮겨 다님)
		if (m_countHotGrid != hotGrid || cur != m_countHotPt)
			::InvalidateRect(hotGrid, &band, FALSE);
		m_countHotGrid = hotGrid;
		m_countHotBand = band;
		m_countHotPt = cur;
	}
}

bool CRuliTissueDlg::VideoCardCountZone(int g, const CRect& card, int which, CRect& zone, bool popupCard)
{
	// DrawVideoCard 의 아래 개수 줄(태그 수 · 배우 수 · 물방울)과 같은 계산 - which 0 = 태그 수, 1 = 배우 수 (아이콘 + 숫자 자리)
	if (VideoImageCardActive() && !popupCard)
		return false;   // [패키지] · [월 모드]: 아래 글자 없음
	const int row = GridRowOf(g);
	if (row < 0 || row >= static_cast<int>(m_view.size()))
		return false;
	return VideoCardCountZoneItem(m_view[row], card, m_vcardH, which, zone);
}

bool CRuliTissueDlg::VideoCardCountZoneItem(int item, const CRect& card, int cardH, int which, CRect& zone)
{
	if (item < 0 || item >= static_cast<int>(m_lib.items.size()))
		return false;
	const VideoItem& v = m_lib.items[item];
	const int tags = static_cast<int>(CVideoLibrary::SplitList(v.tags).size());
	const int actors = static_cast<int>(CVideoLibrary::SplitList(v.actors).size());
	const int drops = v.oCount;
	if ((which == 0 && tags <= 0) || (which == 1 && actors <= 0))
		return false;
	CString tText, aText, oText;
	tText.Format(L"%d", tags);
	aText.Format(L"%d", actors);
	oText.Format(L"%d", drops);
	CClientDC dc(&m_grid);
	CFont* of = dc.SelectObject(GetFont());
	const int iconR = (std::max)(4, m_cardLine * 2 / 5);
	const int gapIcon = DX(3), gapGroup = DX(10);
	const int tw = dc.GetTextExtent(tText).cx, aw = dc.GetTextExtent(aText).cx, ow = dc.GetTextExtent(oText).cx;
	dc.SelectObject(of);
	int total = 0;
	if (tags > 0)
		total += iconR * 2 + gapIcon + tw;
	if (actors > 0)
		total += (total > 0 ? gapGroup : 0) + iconR * 2 + gapIcon + aw;
	if (drops > 0)
		total += (total > 0 ? gapGroup : 0) + iconR * 2 + gapIcon + ow;
	if (v.playCount > 0)
	{
		// 재생 횟수 자리도 가운데 맞춤 계산에 넣음 (DrawVideoCard 와 같게)
		CString pText;
		pText.Format(L"%d", v.playCount);
		CClientDC pdc(&m_grid);
		CFont* pf = pdc.SelectObject(GetFont());
		const int pw = pdc.GetTextExtent(pText).cx;
		pdc.SelectObject(pf);
		total += (total > 0 ? gapGroup : 0) + iconR * 2 + gapIcon + pw;
	}
	int sx = card.left + (card.Width() - total) / 2;
	int w = iconR * 2 + gapIcon + tw;   // 태그 수 자리 (맨 앞)
	if (which == 1)
	{
		if (tags > 0)
			sx += iconR * 2 + gapIcon + tw + gapGroup;
		w = iconR * 2 + gapIcon + aw;
	}
	const int y = card.top + cardH - m_cardPad - m_cardLine;   // 개수 줄 (카드 맨 아래 칸)
	zone = CRect(sx - DX(3), y - m_cardPad / 2, sx + w + DX(3), y + m_cardLine + m_cardPad / 2);
	return true;
}

void CRuliTissueDlg::GridScrolled()
{
	if (VideoWallActive())
	{
		// [월 모드]: 스크롤하는 동안은 모두 일시정지 (0.3초 멈추면 타이머가 다시 재생), 벗어난 칸 정리 · 글자 다시
		m_wallScrollTick = ::GetTickCount64();
		if (m_wallPlaying)
			ApplyWallPlayState(false);
		SyncWallPlayers();
	}
	FollowPreviewPopup();   // 스크롤하자마자 팝업을 카드 자리로 (마우스가 벗어났는지는 CheckPreviewHover 가 살핌)
}

bool CRuliTissueDlg::CardAnchorOfItem(int item, CRect& anchorScreen)
{
	if (item < 0 || !m_grid.GetSafeHwnd())
		return false;
	const int count = GridGetCount();
	for (int g = 0; g < count; ++g)
	{
		const int row = GridRowOf(g);
		if (row < 0 || row >= static_cast<int>(m_view.size()))
			continue;
		bool match = (m_view[row] == item);
		if (!match)
		{
			auto it = m_gridParts.find(g);   // 분할 영상을 합친 카드: 파트 중 하나
			if (it != m_gridParts.end())
				for (int r : it->second)
					if (r >= 0 && r < static_cast<int>(m_view.size()) && m_view[r] == item)
						match = true;
		}
		if (!match)
			continue;
		CRect card;
		if (!m_grid.GetCardRect(g, card))
			return false;
		anchorScreen = CRect(card.left, card.top, card.right, VideoImageCardActive() ? card.bottom : card.top + m_vcardImgH);   // 이미지 영역 (PreviewItemAt 과 같음)
		m_grid.ClientToScreen(&anchorScreen);
		return true;
	}
	return false;
}

std::vector<int> CRuliTissueDlg::SplitPartItems(int idx) const
{
	std::vector<int> out;
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
		return out;
	CString key;
	int num = 0;
	if (SplitPartName(m_lib.items[idx].path, key, num))
	{
		std::vector<std::pair<int, int>> parts;   // (순번, 항목)
		for (size_t i = 0; i < m_lib.items.size(); ++i)
		{
			CString k;
			int n = 0;
			if (SplitPartName(m_lib.items[i].path, k, n) && k.CompareNoCase(key) == 0)
				parts.push_back({ n, static_cast<int>(i) });
		}
		if (parts.size() >= 2)
		{
			std::sort(parts.begin(), parts.end());
			for (const auto& p : parts)
				out.push_back(p.second);
			return out;
		}
	}
	out.push_back(idx);
	return out;
}

void CRuliTissueDlg::SetGearSpin(bool on)
{
	// 설정 버튼 톱니바퀴: 미리보기를 만드는 동안 돌아감 (0.05초마다 9도), 끝나면 제자리
	if (on == m_gearSpinning)
		return;
	m_gearSpinning = on;
	if (on)
		SetTimer(kGearSpinTimer, 50, nullptr);
	else
	{
		KillTimer(kGearSpinTimer);
		m_gearAngle = 0.0;
		if (m_btnSettings.GetSafeHwnd())
		{
			m_btnSettings.SetIconAngle(0.0);
			m_btnSettings.SetTooltip(L"설정");
		}
	}
}

void CRuliTissueDlg::OnBnClickedGenreHide() { SetGenreShow(false); }
void CRuliTissueDlg::OnBnClickedGenreAll()  { SetGenreShow(true); }

void CRuliTissueDlg::SetGenreShow(bool show)
{
	// [장르숨김] ↔ [전체]: 지금 화면(영상 탭 / 배우 출연작 / 제작사 · 레이블 영상) 값만 바꿔 레지스트리에 저장 - 숨기면 고른 장르도 풀림
	const int s = GenreSlot();
	if (s < 0)
		return;
	for (int i = 0; i < 2; ++i)
		if (m_genreBtns[i].GetSafeHwnd())
			m_genreBtns[i].SetChecked((i == 1) == show);
	if (show == m_genreShow[s])
		return;
	m_genreShow[s] = show;
	static const wchar_t* keys[3] = { L"GenreBar", L"GenreBarActor", L"GenreBarStudio" };
	AfxGetApp()->WriteProfileInt(L"Settings", keys[s], show ? 1 : 0);
	if (!show && !m_genreSel[s].IsEmpty())
	{
		m_genreSel[s].Empty();
		CurPageRef() = 0;
	}
	UpdateLeftPane();   // 칩 줄 보이기 / 숨기기 + 다시 배치
	ApplyFilter();
}

void CRuliTissueDlg::SyncGenreKey()
{
	// 배우 출연작 · 제작사 영상 화면: 다른 배우 · 제작사(레이블)로 들어가면 고른 장르를 풂 (영상 탭은 대상 없음)
	const int s = GenreSlot();
	if (s <= 0)
		return;
	CString key;
	key.Format(L"%d|%s", m_catKind, static_cast<LPCWSTR>(m_catValue));
	if (key != m_genreKey[s])
	{
		m_genreKey[s] = key;
		m_genreSel[s].Empty();
	}
}

void CRuliTissueDlg::UpdateGenreBar(const std::vector<int>& before)
{
	const int slot = GenreSlot();
	if (!m_genreBar.GetSafeHwnd() || slot < 0)
		return;
	const CString& sel = m_genreSel[slot];   // 지금 화면의 고른 태그
	// 태그별 건수 (대소문자 무시, 처음 나온 표기로)
	std::map<CString, CGenreChipBar::Item> counts;   // 소문자 → 표시 이름 · 건수
	std::set<CString> seenWork;   // 분할 영상 합쳐 보기: 묶음 = 1건
	for (int i : before)
	{
		std::set<CString> seen;   // 한 영상에 같은 태그가 두 번 있어도 한 번만
		for (const CString& t : CVideoLibrary::SplitList(m_lib.items[i].tags))
		{
			CString name = t;
			name.Trim();
			if (name.IsEmpty())
				continue;
			CString key = name;
			key.MakeLower();
			if (!seen.insert(key).second)
				continue;
			CGenreChipBar::Item& it = counts[key];
			if (it.name.IsEmpty())
				it.name = name;
			if (CountOnce(seenWork, i, key))
				++it.count;
		}
	}
	std::vector<CGenreChipBar::Item> items;
	items.reserve(counts.size() + 1);
	for (auto& kv : counts)
		items.push_back(kv.second);
	// 고른 태그가 지금 결과에 없으면(검색 · 별점으로 빠짐) 0건으로 남겨 둠 → 보이고, 풀 수 있게
	if (!sel.IsEmpty())
	{
		CString key = sel;
		key.MakeLower();
		if (counts.find(key) == counts.end())
		{
			CGenreChipBar::Item it;
			it.name = sel;
			items.push_back(it);
		}
	}
	// 건수 많은 순, 같으면 이름 순
	std::sort(items.begin(), items.end(), [](const CGenreChipBar::Item& a, const CGenreChipBar::Item& b)
	{
		if (a.count != b.count)
			return a.count > b.count;
		return a.name.CompareNoCase(b.name) < 0;
	});
	m_genreBar.SetItems(items, CountWorks(before), sel);   // [전체 N건]
	// 머리 영역 다시 배치는 ApplyFilter 끝(페이지 버튼까지 정해진 뒤)에서
}

void CRuliTissueDlg::OnBnClickedVideoModeGrid()    { SetVideoMode(0); }
void CRuliTissueDlg::OnBnClickedVideoModeList()    { SetVideoMode(1); }
void CRuliTissueDlg::OnBnClickedVideoModePackage() { SetVideoMode(2); }
void CRuliTissueDlg::OnBnClickedVideoModeWall()    { SetVideoMode(3); }
void CRuliTissueDlg::OnBnClickedVideoModeLabel()   { SetVideoMode(4); }

void CRuliTissueDlg::SetVideoMode(int mode)
{
	// [격자] / [리스트] / [패키지]: 지금 영상 화면(영상 탭 / 배우 출연작 / 제작사 / 태그 / 컬렉션 영상) 값만 바꿔 레지스트리에 저장
	const int slot = VideoViewSlot();
	if (slot < 0)
		return;
	mode = (std::max)(0, (std::min)(4, mode));
	if (mode == 4 && slot != 2)
		return;   // [레이블] 은 제작사 · 레이블 영상 화면만
	for (int i = 0; i < 5; ++i)
		if (m_videoModeBtns[i].GetSafeHwnd())
			m_videoModeBtns[i].SetChecked(i == mode);
	if (mode == m_videoView[slot])
		return;
	const bool labelChanged = (mode == 4) != (m_videoView[slot] == 4);
	m_videoView[slot] = mode;
	const bool list = (mode == 1);
	static const wchar_t* vkeys[5] = { L"VideoViewMode", L"VideoViewModeActor", L"VideoViewModeStudio", L"VideoViewModeTag", L"VideoViewModeCollection" };
	AfxGetApp()->WriteProfileInt(L"Settings", vkeys[slot], mode);
	if (list)
		AutoSizeListColumns();
	m_overlayFade.clear();
	StopWallPlayers();   // [월 모드] 재생 창 정리 (월 모드면 아래에서 새 배치로 다시)
	m_pkgPopup.Hide();   // [패키지] · [레이블] 팝업 정리
	m_pkgHoverG = -1;
	SetupActorCards();   // 격자 칸 크기 ([격자] 가로 카드 / [패키지] 세로 카드 / [월 모드] 16:9 이미지 · 여백 0 / [레이블] 폭 전체 줄)
	UpdateLeftPane();    // 목록 보이기 / 격자 머리 영역만 + 다시 배치
	if (labelChanged)
		ApplyFilter();   // [레이블]: 레이블 → 품번 묶음 순서 + 묶음 머리줄 (들어가고 나올 때 순서를 다시)
	m_grid.Refresh();
	SyncWallPlayers();
	UpdateSortArrows();
	const int row = GetSelectedRow();
	// 뷰 모드를 바꾸면 스크롤은 늘 처음으로 (선택 항목 위치로 따라가지 않음)
	(void)row;
	if (list)
	{
		if (m_list.GetItemCount() > 0)
			m_list.EnsureVisible(0, FALSE);
		m_list.Scroll(CSize(-m_list.GetScrollPos(SB_HORZ), 0));
		m_list.Invalidate(FALSE);
		m_list.SetFocus();
	}
	else
	{
		m_grid.ScrollToTop();
		m_grid.Invalidate(FALSE);
		m_grid.SetFocus();
	}
}

CString CRuliTissueDlg::ListPartLabel(int itemIdx) const
{
	// 분할 영상: 파일 순번 "(2/3)" - 카드와 같은 기준 (파일 이름 마지막 '_' 오른쪽 숫자, 같은 묶음 파일이 2개 이상일 때만)
	if (itemIdx < 0 || itemIdx >= static_cast<int>(m_lib.items.size()))
		return CString();
	CString key;
	int num = 0;
	if (!SplitPartName(m_lib.items[itemIdx].path, key, num))
		return CString();
	const auto pit = m_partTotal.find(key);
	if (pit == m_partTotal.end() || pit->second <= 1)
		return CString();
	CString part;
	part.Format(L"(%d/%d)", num, pit->second);
	return part;
}

void CRuliTissueDlg::AutoSizeListColumns()
{
	// [리스트] 열 폭 자동: 목록 클라이언트 폭(세로 스크롤바 제외)에 꽉 차게
	//  - 커버(체크 칸 포함) · 별점은 내용에 맞춘 고정 폭
	//  - 나머지는 최소 폭을 먼저 주고, 남는 폭을 비율(가중치)대로 나눔 → 창이 좁아 최소 폭 합보다 작으면 최소 폭 그대로 (가로 스크롤)
	if (!m_list.GetSafeHwnd() || !VideoListActive())
		return;
	CRect client;
	m_list.GetClientRect(&client);
	const int avail = client.Width();
	if (avail <= 0)
		return;
	struct Col { int idx; int minW; int weight; };   // weight 0 = 고정 (minW 그대로)
	const int stateW = ::GetSystemMetrics(SM_CXSMICON) + 6;
	const Col cols[] = {
		{ LC_COVER,    stateW + m_listCoverW + 8, 0 },
		{ LC_CODE,     DX(68),  2 },   // 굵은 큰 글꼴 + 순번 "(2/3)"
		{ LC_RELEASE,  DX(46),  1 },
		{ LC_RATING,   CStarRatingCtrl::StarsWidth(m_listStarBandH, 5) + DX(18) + 8, 0 },
		{ LC_DURATION, DX(38),  1 },
		{ LC_PLAY,     DX(34),  0 },   // 재생 횟수
		{ LC_STUDIO,   DX(70),  3 },
		{ LC_ACTORS,   DX(80),  4 },
		{ LC_TAGS,     DX(100), 6 },
	};
	int minSum = 0, weightSum = 0;
	for (const Col& c : cols)
	{
		minSum += c.minW;
		weightSum += c.weight;
	}
	const int extra = (std::max)(0, avail - minSum);
	int given = 0, lastFlex = -1;
	std::vector<int> widths;
	for (size_t i = 0; i < _countof(cols); ++i)
	{
		int w = cols[i].minW;
		if (cols[i].weight > 0 && weightSum > 0)
		{
			const int add = extra * cols[i].weight / weightSum;
			w += add;
			given += add;
			lastFlex = static_cast<int>(i);
		}
		widths.push_back(w);
	}
	if (lastFlex >= 0)
		widths[lastFlex] += extra - given;   // 나눗셈 나머지는 마지막 늘어나는 열(태그)에 → 정확히 꽉 참
	m_list.SetRedraw(FALSE);
	bool changed = false;
	for (size_t i = 0; i < _countof(cols); ++i)
		if (m_list.GetColumnWidth(cols[i].idx) != widths[i])
		{
			m_list.SetColumnWidth(cols[i].idx, widths[i]);
			changed = true;
		}
	m_list.SetRedraw(TRUE);
	if (changed)
		m_list.Invalidate(FALSE);
}

bool CRuliTissueDlg::ListStarBand(int row, CRect& band)
{
	// 별점 칸 안 왼쪽, 세로 가운데 (높이 = 상세 별점 컨트롤)
	CRect cell;
	if (!m_list.GetSubItemRect(row, LC_RATING, LVIR_BOUNDS, cell))
		return false;
	const int h = (std::min)(static_cast<int>(cell.Height()), m_listStarBandH);
	const int y = cell.top + (cell.Height() - h) / 2;
	band.SetRect(cell.left + 6, y, cell.right - 2, y + h);
	return band.Width() > 0;
}

void CRuliTissueDlg::SetListStarHover(int row, int val)
{
	if (row == m_listStarHoverRow && val == m_listStarHoverVal)
		return;
	const int oldRow = m_listStarHoverRow;
	m_listStarHoverRow = row;
	m_listStarHoverVal = val;
	CRect cell;
	if (oldRow >= 0 && m_list.GetSubItemRect(oldRow, LC_RATING, LVIR_BOUNDS, cell))
		m_list.InvalidateRect(&cell, FALSE);
	if (row >= 0 && row != oldRow && m_list.GetSubItemRect(row, LC_RATING, LVIR_BOUNDS, cell))
		m_list.InvalidateRect(&cell, FALSE);
	else if (row >= 0 && m_list.GetSubItemRect(row, LC_RATING, LVIR_BOUNDS, cell))
		m_list.InvalidateRect(&cell, FALSE);
}

BOOL CRuliTissueDlg::PreTranslateMessage(MSG* pMsg)
{
	// 영상 상세 재생 기록: 마우스 오버 (아이콘 + 횟수 + 날짜 자리만) → 강조색
	if (m_playInfo.GetSafeHwnd() && pMsg->hwnd == m_playInfo.GetSafeHwnd())
	{
		if (pMsg->message == WM_MOUSEMOVE)
		{
			if (!m_playInfoTracking)
			{
				TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, m_playInfo.GetSafeHwnd(), 0 };
				m_playInfoTracking = ::TrackMouseEvent(&tme) != FALSE;
			}
			const bool over = static_cast<short>(LOWORD(pMsg->lParam)) < m_playInfoContentW;
			if (over != m_playInfoHover)
			{
				m_playInfoHover = over;
				m_playInfo.Invalidate(FALSE);
			}
		}
		else if (pMsg->message == WM_MOUSELEAVE)
		{
			m_playInfoTracking = false;
			if (m_playInfoHover)
			{
				m_playInfoHover = false;
				m_playInfo.Invalidate(FALSE);
			}
		}
	}
	// 내장 플레이어: 포커스가 글자 입력 칸이 아니면 단축키는 플레이어로 (Space · ← → · ↑ ↓ · F · Esc …)
	//  (플레이어에 포커스가 있으면 플레이어가 먼저 처리 - CPlayerView::PreTranslateMessage)
	if (m_playerOn && pMsg->message == WM_KEYDOWN && m_player.GetSafeHwnd())
	{
		bool typing = false;
		if (CWnd* f = GetFocus())
		{
			wchar_t cls[64] = {};
			::GetClassNameW(f->GetSafeHwnd(), cls, _countof(cls));
			typing = _wcsicmp(cls, L"Edit") == 0 || _wcsnicmp(cls, L"RichEdit", 8) == 0
				|| _wcsicmp(cls, L"ComboBox") == 0 || _wcsicmp(cls, L"SysDateTimePick32") == 0;
		}
		const bool ctrlAlt = (::GetKeyState(VK_CONTROL) & 0x8000) || (::GetKeyState(VK_MENU) & 0x8000);
		if (!typing && !ctrlAlt && m_player.HandleKey(static_cast<UINT>(pMsg->wParam)))
			return TRUE;
	}
	// 설정 버튼 오른쪽 클릭: 미리보기를 만드는 중이면 [미리보기 만들기 중단]
	if (pMsg->message == WM_RBUTTONUP && pMsg->hwnd == m_btnSettings.GetSafeHwnd() && m_prevBusy && !m_prevStopped)
	{
		CMenu menu;
		menu.CreatePopupMenu();
		CString t;
		t.Format(L"미리보기 만들기 중단 (%d / %d)", m_prevDone + 1, m_prevTotal);
		menu.AppendMenu(MF_STRING, 1, t);
		CPoint pt;
		::GetCursorPos(&pt);
		if (DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, this) == 1)
			StopPreviews();
		return TRUE;
	}
	// [리스트] 별점 칸 마우스 오버: 상세 별점 컨트롤처럼 마우스 위치까지 별 미리 보기 (오버 중인 줄만 - 누르면 그 줄을 고르고 저장)
	if (pMsg->hwnd == m_list.GetSafeHwnd() && VideoListActive())
	{
		if (pMsg->message == WM_MOUSEMOVE)
		{
			if (!m_listTrackLeave)
			{
				TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, m_list.GetSafeHwnd(), 0 };
				m_listTrackLeave = ::TrackMouseEvent(&tme) != FALSE;
			}
			LVHITTESTINFO hit = {};
			hit.pt = CPoint(static_cast<short>(LOWORD(pMsg->lParam)), static_cast<short>(HIWORD(pMsg->lParam)));
			const int row = m_list.SubItemHitTest(&hit);
			int val = -1;
			CRect band;
			if (row >= 0 && row < static_cast<int>(m_view.size()) && hit.iSubItem == LC_RATING && !IsItemOffline(m_view[row]) && ListStarBand(row, band))
			{
				const int h = CStarRatingCtrl::HitStarIn(band, hit.pt, 5);
				if (h > 0)
					val = h;
			}
			if (val > 0)
				SetListStarHover(row, val);
			else
				SetListStarHover(-1, -1);
		}
		else if (pMsg->message == WM_MOUSELEAVE)
		{
			m_listTrackLeave = false;
			SetListStarHover(-1, -1);
		}
	}
	return CDialogEx::PreTranslateMessage(pMsg);
}

bool CRuliTissueDlg::ListCoverRect(int row, CRect& rc)
{
	// 첫 열의 글자 자리(체크 칸 · 빈 아이콘 오른쪽) 안에 커버 크기만큼 (세로 가운데)
	CRect label;
	if (!m_list.GetSubItemRect(row, 0, LVIR_LABEL, label))
		return false;
	const int h = (std::min)(static_cast<int>(label.Height()) - 4, m_listCoverH - 4);
	const int w = (std::min)(static_cast<int>(label.Width()) - 4, m_listCoverW);
	if (w <= 0 || h <= 0)
		return false;
	const int x = label.left + 2, y = label.top + (label.Height() - h) / 2;
	rc.SetRect(x, y, x + w, y + h);
	return true;
}

void CRuliTissueDlg::OnNmClickList(NMHDR* pNMHDR, LRESULT* pResult)
{
	// [리스트] 첫 열 체크 칸 클릭 = 그 영상 체크 전환 (가상 목록이라 직접 처리)
	*pResult = 0;
	const NMITEMACTIVATE* p = reinterpret_cast<const NMITEMACTIVATE*>(pNMHDR);
	LVHITTESTINFO hit = {};
	hit.pt = p->ptAction;
	const int row = m_list.SubItemHitTest(&hit);
	if (row >= 0 && row < static_cast<int>(m_view.size()) && hit.iSubItem == LC_RATING && VideoListActive())
	{
		// 별점 열 클릭: 상세 별점 컨트롤을 누른 것과 같음 (같은 별 다시 = 없음, 바로 저장)
		CRect band;
		const int val = ListStarBand(row, band) ? CStarRatingCtrl::HitStarIn(band, p->ptAction, 5) : 0;
		if (val > 0 && m_view[row] == m_curItem && m_starRating.IsWindowEnabled())
		{
			const int now = m_starRating.GetRating();
			m_starRating.SetRating(val == now ? 0 : val);
			SetListStarHover(-1, -1);
			OnDetailsChanged();
			CommitDetails();
			m_grid.Invalidate(FALSE);
			if (row < m_list.GetItemCount())
				m_list.RedrawItems(row, row);
		}
		return;
	}
	if (row < 0 || row >= static_cast<int>(m_view.size()) || !(hit.flags & LVHT_ONITEMSTATEICON))
		return;
	CString key = m_lib.items[m_view[row]].path;
	key.MakeLower();
	if (!m_videoChecked.erase(key))
		m_videoChecked.insert(key);
	m_list.RedrawItems(row, row);
}

void CRuliTissueDlg::OnBnClickedVideoViewH() { SetVideoPortrait(false); }
void CRuliTissueDlg::OnBnClickedVideoViewV() { SetVideoPortrait(true); }

void CRuliTissueDlg::SetVideoPortrait(bool portrait)
{
	// [가로] ↔ [세로] 격자: 지금 화면(영상 탭 / 배우 출연작 / 제작사 영상 / 태그 영상) 값만 바꿔 레지스트리에 저장
	const int s = VideoViewSlot();
	if (s < 0 || s >= 4)
		return;   // (예전 [가로|세로] - 지금은 버튼을 숨겨 [패키지] 로 대신)
	for (int i = 0; i < 2; ++i)
		if (m_videoViewBtns[i].GetSafeHwnd())
			m_videoViewBtns[i].SetChecked((i == 1) == portrait);
	if (portrait == m_videoPortrait[s])
		return;
	m_videoPortrait[s] = portrait;
	static const wchar_t* pkeys[4] = { L"VideoPortrait", L"VideoPortraitActor", L"VideoPortraitStudio", L"VideoPortraitTag" };
	AfxGetApp()->WriteProfileInt(L"Settings", pkeys[s], portrait ? 1 : 0);
	m_overlayFade.clear();
	SetupActorCards();     // 영상 격자 칸 크기 (세로 카드 / 가로 카드)
	m_grid.Refresh();
	m_grid.Invalidate(FALSE);
	if (GridIdxOf(GetSelectedRow()) >= 0)
		m_grid.OnSelectionChanged();   // 고른 카드가 보이게
	m_grid.SetFocus();
}

void CRuliTissueDlg::CarryPreviewFiles(const CString& oldPath, const CString& newPath)
{
	// 영상 경로가 바뀐 뒤 (호출하는 곳은 v.path 를 이미 새 경로로 바꿈)
	//  - 미리보기: 파일 이름 = 영상마다 DB 에 저장한 키 → 파일은 옮기지 않음. 아직 키가 없던 영상이면 옛 경로로 키를 정함 (이미 만든 미리보기 이름 그대로)
	//  - 이동식 디스크 커버 캐시는 경로로 이름이 정해짐 → 새 경로 이름으로 따라 옮김
	for (const VideoItem& v : m_lib.items)
		if (v.path.CompareNoCase(newPath) == 0 || v.path.CompareNoCase(oldPath) == 0)
			m_lib.FixPreviewKey(v, oldPath);
	const CString oldCache = m_lib.CoverCacheFile(oldPath), newCache = m_lib.CoverCacheFile(newPath);
	auto carry = [](const CString& from, const CString& to)
	{
		if (from.IsEmpty() || to.IsEmpty() || from.CompareNoCase(to) == 0 || !::PathFileExistsW(from))
			return;
		for (int i = 0; i < 8; ++i)
		{
			if (::MoveFileExW(from, to, MOVEFILE_REPLACE_EXISTING))
				return;
			const DWORD e = ::GetLastError();
			if (e != ERROR_SHARING_VIOLATION && e != ERROR_ACCESS_DENIED)
				return;
			::Sleep(150);   // 재생기 · 월 모드 칸이 파일을 놓을 때까지
		}
	};
	carry(oldCache, newCache);
	m_previewExists.clear();
}

// ---------------------------------------------------------------------------
// 작업 DB 반영

void CRuliTissueDlg::UpdateApplyDbButton()
{
	if (CWnd* w = GetDlgItem(IDC_BTN_APPLYDB))
		w->EnableWindow((m_lib.HasUnappliedChanges() && !m_lib.DbBroken()) || CVideoLibrary::HasUnsavedImages());
}

void CRuliTissueDlg::OnBnClickedApplyDb()
{
	CommitDetails();   // 편집 중인 상세 정보도 먼저 저장
	const bool info = m_lib.HasUnappliedChanges() && !m_lib.DbBroken();
	const bool images = CVideoLibrary::HasUnsavedImages();
	if (!info && !images)
	{
		UpdateApplyDbButton();
		return;
	}
	CWaitCursor wait;
	CString msg;
	bool failed = false;
	// 정보 DB: 작업 DB → library.vmdb
	if (info)
	{
		if (m_lib.ApplyWorkDb())
			msg = L"DB";
		else
		{
			failed = true;
			AfxMessageBox(L"DB 에 반영하지 못했습니다 (파일이 사용 중이거나 쓰기 권한 없음).", MB_ICONWARNING);
		}
	}
	// 이미지 변경: 캐시 → images.vmdb (캐시는 종료 때 지움)
	if (images)
	{
		CString err;
		const int r = CVideoLibrary::SaveImageDb(&err);
		if (r >= 0)
			msg += msg.IsEmpty() ? L"이미지 DB" : L" · 이미지 DB";
		else
		{
			failed = true;
			AfxMessageBox(L"이미지 DB 를 저장하지 못했습니다.\n" + err, MB_ICONWARNING);
		}
	}
	// 이동식 디스크 영상의 커버 캐시도 covers.vmdb 에 (새 커버가 있을 때만, 캐시는 종료 때 지움)
	{
		CString err;
		const int r = m_lib.SaveCoverDb(&err);
		if (r > 0)
			msg += msg.IsEmpty() ? L"커버 DB" : L" · 커버 DB";
		else if (r < 0)
		{
			failed = true;
			AfxMessageBox(L"커버 DB 를 저장하지 못했습니다.\n" + err, MB_ICONWARNING);
		}
	}
	if (!msg.IsEmpty())
		SetDlgItemText(IDC_STATIC_STATUS, msg + (failed ? L" 일부만 반영했습니다." : L" 에 반영했습니다."));
	UpdateApplyDbButton();
}

// ---------------------------------------------------------------------------
// 재 스캔: 새로고침 + 이미 저장된 영상에도 폴더 구조 다시 적용

void CRuliTissueDlg::OnBnClickedRescan()
{
	if (AfxMessageBox(L"재 스캔할까요?\n\n"
		L"등록 폴더를 다시 읽고, 이미 저장된 영상에도 영상 폴더의 정보 txt 와 폴더 구조를 다시 적용해\n"
		L"비어 있는 칸(제목 · 발매일 · 배우 · 제작사 · 태그 · 메모 등)을 채웁니다. (값이 있는 칸은 바꾸지 않음)\n\n"
		L"영상이 많으면 시간이 걸릴 수 있습니다.",
		MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
		return;
	CommitDetails();
	const CString keep = (m_curItem >= 0) ? m_lib.items[m_curItem].path : CString();

	int added = 0, removed = 0, relinked = 0, filled = 0;
	{
		CWaitCursor wait;
		BeginLibraryChange();
		m_lib.Refresh(added, removed, &relinked);   // 새 파일 · 없어진 파일 · 경로가 바뀐 파일
		// 저장된 영상도 폴더/파일 이름에서 비어 있는 배우 · 스튜디오 · 발매일을 다시 채움 (값이 있는 칸은 그대로)
		for (VideoItem& v : m_lib.items)
		{
			const VideoItem before = v;
			m_lib.ApplyFolderStructure(v);   // 영상 폴더 txt → 폴더 구조 순서로 빈칸 채움
			if (v.code != before.code || v.actors != before.actors || v.studio != before.studio || v.release != before.release ||
				v.title != before.title || v.tags != before.tags || v.memo != before.memo ||
				v.rating != before.rating || v.oCount != before.oCount || v.censor != before.censor)
				++filled;
		}
		m_lib.SyncActorsFromVideos();   // 새 배우 추가 (배우 폴더의 사진 · 텍스트 정보 포함)
		m_lib.SyncNamedFromVideos();
		ResetThumbnails();
		m_lib.Save();
		RebuildActorGrid();
		m_catsDirty = true;
		ApplyFilter();
		SelectPath(keep);
		if (m_curItem >= 0)
			ShowDetails(m_curItem);   // 채워진 배우 · 스튜디오 · 발매일을 상세 정보에도
	}

	CString s;
	s.Format(L"재 스캔 완료: txt · 폴더 구조로 정보를 채운 영상 %d개, 경로가 바뀐 파일 %d개 다시 연결, 새 파일 %d개 임시 목록에 추가, 없어진 파일 %d개 제거",
		filled, relinked, added, removed);
	m_staticStatus.SetWindowText(s);
}

// ---------------------------------------------------------------------------
// 정보 txt 생성: 영상 정보 → 영상 폴더\영상이름.txt, 배우 정보 → 배우 폴더\배우폴더이름.txt

// ---------------------------------------------------------------------------
// F1 설명서: help\index.html (프로그램 폴더 또는 그 위 폴더) 을 기본 브라우저로, 화면에 맞는 장(#topic)으로

CString CRuliTissueDlg::HelpTopic() const
{
	if (m_homeOn)
		return L"home";   // 홈 화면
	switch (m_mode)
	{
	case MODE_ACTOR:      return m_drill.IsEmpty() ? L"actor" : L"actor-drill";
	case MODE_STUDIO:     return m_drill.IsEmpty() ? L"studio" : L"studio-drill";
	case MODE_TAG:        return L"tag";
	case MODE_COLLECTION: return L"collection";
	default:              return L"video";
	}
}

void CRuliTissueDlg::ShowHelp(HWND active)
{
	// 떠 있는 창(대화상자)에 맞는 장 - 모르는 창이면 메인 화면 기준
	CString topic = HelpTopic();
	if (m_playerOn)
		topic = L"player";   // 내장 플레이어 화면 (전체 화면 포함)
	CWnd* w = active ? CWnd::FromHandlePermanent(active) : nullptr;
	if (dynamic_cast<CSeriesDlg*>(w))           topic = L"series";
	else if (dynamic_cast<CSettingsDlg*>(w))    topic = L"settings";
	else if (dynamic_cast<CActorDlg*>(w))       topic = L"manage-actor";
	else if (dynamic_cast<CFileManageDlg*>(w))  topic = L"manage-file";
	else if (dynamic_cast<CVideoCheckDlg*>(w))  topic = L"video-check";
	else if (dynamic_cast<CDupCheckDlg*>(w))    topic = L"dup-check";
	else if (dynamic_cast<CStorageDlg*>(w))     topic = L"storage";
	else if (dynamic_cast<CPluginRunDlg*>(w) || dynamic_cast<CPluginPickDlg*>(w)) topic = L"plugin";
	else if (dynamic_cast<CCoverPickDlg*>(w))   topic = L"cover-pick";
	else if (dynamic_cast<CTextInfoDlg*>(w) || dynamic_cast<CTagLinkDlg*>(w)) topic = L"input";
	else if (dynamic_cast<CNameListDlg*>(w))
	{
		CString title;
		w->GetWindowText(title);
		topic = (title.Find(L"태그") >= 0) ? L"manage-tag" : L"manage-studio";
	}
	OpenHelpFile(topic);
}

void CRuliTissueDlg::OpenHelpFile(const CString& topic)
{
	// help\index.html 찾기: 실행 파일 폴더부터 위로 3단계 (개발 중에는 x64\Debug → 프로젝트 폴더)
	wchar_t exe[MAX_PATH] = {};
	::GetModuleFileNameW(nullptr, exe, MAX_PATH);
	CString dir(exe);
	CString file;
	for (int up = 0; up <= 3 && file.IsEmpty(); ++up)
	{
		const int slash = dir.ReverseFind(L'\\');
		if (slash < 0)
			break;
		dir = dir.Left(slash);
		const CString cand = dir + L"\\help\\index.html";
		if (::PathFileExistsW(cand))
			file = cand;
	}
	if (file.IsEmpty())
	{
		AfxMessageBox(L"설명서 파일(help\\index.html)을 찾을 수 없습니다.\n\n"
			L"프로그램(RuliTissue.exe) 폴더에 help 폴더를 함께 두세요.", MB_ICONINFORMATION);
		return;
	}
	// file:///D:/…/index.html#topic - 파일을 그냥 열면 #장 이 빠지므로 브라우저 실행 파일에 주소로 넘김
	CString url = L"file:///" + file;
	url.Replace(L'\\', L'/');
	url.Replace(L" ", L"%20");
	if (!topic.IsEmpty())
		url += L"#" + topic;
	wchar_t browser[MAX_PATH] = {};
	DWORD len = MAX_PATH;
	if (SUCCEEDED(::AssocQueryStringW(ASSOCF_NONE, ASSOCSTR_EXECUTABLE, L"http", L"open", browser, &len)) && browser[0])
	{
		const CString args = L"\"" + url + L"\"";
		if (reinterpret_cast<INT_PTR>(::ShellExecuteW(nullptr, L"open", browser, args, nullptr, SW_SHOWNORMAL)) > 32)
			return;
	}
	::ShellExecuteW(nullptr, L"open", file, nullptr, nullptr, SW_SHOWNORMAL);   // 브라우저를 못 찾으면 장 없이 열기
}
