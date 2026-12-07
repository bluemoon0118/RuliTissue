#include "pch.h"
#include "RuliTissueDlgShared.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// 메인 창 - 정보 가져오기 · 이미지: 영상 / 배우 정보 텍스트 붙여넣기 · 끌어다 놓기, 목록 텍스트 내보내기 / 가져오기, 플러그인 실행,
//  영상 이미지(바꾸기 · 찾기 · 커버 고르기 · 스크린샷으로) · 이미지 보기
//  (CRuliTissueDlg 를 주제별 .cpp 로 나눈 것 - 선언은 RuliTissueDlg.h)

void CRuliTissueDlg::ExportListText(int what, CWnd* owner)
{
	CommitDetails();
	static const LPCWSTR defNames[5] = { L"actors.txt", L"studios.txt", L"tags.txt", L"videos.txt", L"series.txt" };
	static const LPCWSTR kinds[5] = { L"배우", L"제작사", L"태그", L"영상", L"품번" };
	what = (std::max)(0, (std::min)(4, what));
	CFileDialog fd(FALSE, L"txt", defNames[what], OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST,
		L"텍스트 파일 (*.txt)|*.txt|모든 파일 (*.*)|*.*||", owner);
	if (fd.DoModal() != IDOK)
		return;
	if (!m_lib.ExportListFile(what, fd.GetPathName()))
	{
		AfxMessageBox(L"파일을 저장하지 못했습니다.\n\n" + fd.GetPathName(), MB_ICONWARNING);
		return;
	}
	CString msg;
	msg.Format(L"%s DB 를 텍스트로 내보냈습니다 (암호화 안 함, UTF-8).\n\n%s\n\n"
		L"한 줄에 한 항목, 칸은 탭으로 구분합니다. 고친 뒤 [불러와 일괄 등록]으로 다시 넣을 수 있습니다.",
		kinds[what], static_cast<LPCWSTR>(fd.GetPathName()));
	AfxMessageBox(msg, MB_ICONINFORMATION);
}

void CRuliTissueDlg::ImportListText(int what, CWnd* owner)
{
	CommitDetails();
	static const LPCWSTR kinds[5] = { L"배우", L"제작사", L"태그", L"영상", L"품번" };
	what = (std::max)(0, (std::min)(4, what));
	CFileDialog fd(TRUE, L"txt", nullptr, OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST,
		L"텍스트 파일 (*.txt)|*.txt|모든 파일 (*.*)|*.*||", owner);
	if (fd.DoModal() != IDOK)
		return;
	CString ask;
	ask.Format(L"이 파일로 %s 을(를) 일괄 등록할까요?\n\n%s\n\n"
		L"없는 항목은 새로 추가하고, 이미 있는 항목(배우 = 고유 번호 · 이름, 영상 = 파일 경로, 품번 = 제작사 + 접두어, 나머지 = 이름)은 파일에 값이 있는 칸만 덮어씁니다 (빈 칸은 그대로).",
		kinds[what], static_cast<LPCWSTR>(fd.GetPathName()));
	if (AfxMessageBox(ask, MB_YESNO | MB_ICONQUESTION) != IDYES)
		return;
	int added = 0, updated = 0;
	if (!m_lib.ImportListFile(what, fd.GetPathName(), added, updated))
	{
		AfxMessageBox(L"파일을 읽지 못했습니다.\n\n" + fd.GetPathName(), MB_ICONWARNING);
		return;
	}
	if (what == CVideoLibrary::EXPORT_VIDEOS)
	{
		m_lib.SyncActorsFromVideos();       // 영상에만 있는 배우 · 제작사 · 태그 이름을 목록에 추가
		m_lib.SyncNamedFromVideos();
		m_lib.NormalizeAllVideoActors();
	}
	if (what == CVideoLibrary::EXPORT_SERIES || what == CVideoLibrary::EXPORT_STUDIOS)
		m_lib.RefreshDerivedLabels();       // 영상 레이블 = 품번 DB 의 레이블 (가져온 레이블 반영)
	if (what == CVideoLibrary::EXPORT_ACTORS)
	{
		m_lib.CleanupActorAliases();        // 이름과 같은 별칭 정리
		m_lib.NormalizeAllVideoActors();    // 새 별칭으로 적힌 영상 배우 → 배우 이름 + 참여 별칭
	}
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	// 화면 갱신
	ResetThumbnails();   // 사진 · 이미지가 바뀌었을 수 있음
	MarkCategoriesDirty();
	RebuildCategories();
	ApplyFilter();
	if (IsActorGridMode())
		ShowActorInfo(SelectedActorIndex());
	UpdateStatus();
	CString msg;
	msg.Format(L"%s 일괄 등록을 마쳤습니다.\n\n새로 추가: %d개\n바뀐 항목: %d개", kinds[what], added, updated);
	AfxMessageBox(msg, MB_ICONINFORMATION);
}

void CRuliTissueDlg::AppendPluginMenu(CMenu& menu, LPCWSTR target, const std::vector<int>& items, UINT flags, bool separatorBefore)
{
	// [플러그인 ▸] 하위 메뉴: 켜진 그 대상의 플러그인 (관리 도구는 플러그인이 없어도 [플러그인 관리...] 를 둠)
	const bool tool = (wcscmp(target, L"tool") == 0);
	const std::vector<PluginInfo> list = PluginHost::LoadUsable(target);
	if (list.empty() && !tool)
		return;   // 영상 · 배우 메뉴: 플러그인이 없으면 메뉴도 없음
	m_ctxPlugins.clear();
	m_ctxPluginItems = items;
	CMenu sub;
	sub.CreatePopupMenu();
	for (const PluginInfo& p : list)
	{
		if (m_ctxPlugins.size() >= static_cast<size_t>(ID_PLUGIN_LAST - ID_PLUGIN_FIRST + 1))
			break;
		sub.AppendMenu(MF_STRING, ID_PLUGIN_FIRST + static_cast<UINT>(m_ctxPlugins.size()), p.menu);
		m_ctxPlugins.push_back(p);
	}
	if (tool)
	{
		if (!list.empty())
			sub.AppendMenu(MF_SEPARATOR);
		sub.AppendMenu(MF_STRING, ID_MANAGE_PLUGINS, L"플러그인 관리...");
	}
	CString title = L"플러그인";
	if (!tool && items.size() > 1)
		title.Format(L"플러그인(%d)", static_cast<int>(items.size()));
	if (separatorBefore)
		menu.AppendMenu(MF_SEPARATOR);
	menu.AppendMenu(MF_POPUP | flags, reinterpret_cast<UINT_PTR>(sub.Detach()), title);
}

void CRuliTissueDlg::OnPluginCommand(UINT nID)
{
	const size_t k = nID - ID_PLUGIN_FIRST;
	if (k >= m_ctxPlugins.size())
		return;
	const PluginInfo p = m_ctxPlugins[k];
	const std::vector<int> items = m_ctxPluginItems;
	RunPlugin(p, p.target, items);
}

void CRuliTissueDlg::OnManagePlugins()
{
	m_settingsStartPage = 4;   // 설정 창 [플러그인] 탭
	OnBnClickedSettings();
}

void CRuliTissueDlg::RunPlugin(const PluginInfo& p, LPCWSTR target, const std::vector<int>& items)
{
	// 요청 JSON → 실행 창 (진행 · 중단) → 결과 JSON → 항목마다 붙여넣기와 같은 확인 창으로 적용
	CommitDetails();
	const bool isVideo = (wcscmp(target, L"video") == 0), isActor = (wcscmp(target, L"actor") == 0);
	auto q = [](const CString& s) { return Json::Quote(s); };

	// 플러그인 임시 폴더 (%TEMP%\RuliTissue\plugin): 플러그인이 받은 이미지 · 받아 둔 URL 이미지를 두는 곳, 실행 전 · 끝난 뒤 비움
	CString tempDir;
	{
		wchar_t t[MAX_PATH] = {};
		::GetTempPathW(MAX_PATH, t);
		tempDir = CString(t) + L"RuliTissue";
		::CreateDirectoryW(tempDir, nullptr);
		tempDir += L"\\plugin";
		::CreateDirectoryW(tempDir, nullptr);
	}
	auto clearTemp = [&tempDir]()
	{
		WIN32_FIND_DATAW fd = {};
		HANDLE f = ::FindFirstFileW(tempDir + L"\\*", &fd);
		if (f == INVALID_HANDLE_VALUE)
			return;
		do
		{
			if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				::DeleteFileW(tempDir + L"\\" + fd.cFileName);
		} while (::FindNextFileW(f, &fd));
		::FindClose(f);
	};
	clearTemp();
	::SetEnvironmentVariableW(L"RULITISSUE_TEMP_DIR", tempDir);
	::SetEnvironmentVariableW(L"RULIMANAGER_TEMP_DIR", tempDir);   // 예전 이름 (RuliManager 때 만든 플러그인용)

	std::vector<int> targets;   // 요청에 넣은 항목 (id = 이 목록의 번호)
	std::vector<CString> targetKeys;   // 그 항목의 경로(영상) / 이름(배우) - 적용 중 배우 병합으로 번호가 바뀌어도 다시 찾음
	std::set<CString> partGroups;      // 분할 영상은 묶음마다 한 번만 보냄 (적용할 때 SyncPartGroup 으로 다른 파트도 같은 정보 - 합쳐 보기에서 파트가 모두 체크돼 두 번 처리되던 것)
	CString req;
	req.Format(L"{\"api\":%d,\"app\":\"RuliTissue\",\"appVersion\":\"%s\",\"action\":%s,\"plugin\":%s,\"dataDir\":%s,\"tempDir\":%s",
		PluginHost::kApiVersion, _T(APP_VERSION_STR), static_cast<LPCWSTR>(q(target)), static_cast<LPCWSTR>(q(p.id)),
		static_cast<LPCWSTR>(q(CVideoLibrary::GetDataDir())), static_cast<LPCWSTR>(q(tempDir)));
	if (isVideo || isActor)
	{
		req += L",\"items\":[";
		for (int idx : items)
		{
			CString one;
			if (isVideo)
			{
				if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()) || IsItemOffline(idx))
					continue;   // 연결 안 된 이동식 디스크의 영상은 빼고
				{
					CString group = CVideoLibrary::PartGroupPath(m_lib.items[idx].path);
					group.MakeLower();
					if (!partGroups.insert(group).second)
						continue;   // 같은 묶음의 다른 파트는 이미 넣음
				}
				const VideoItem& v = m_lib.items[idx];
				CString folder = v.path;
				const int slash = folder.ReverseFind(L'\\');
				if (slash > 0)
					folder = folder.Left(slash);
				one.Format(L"{\"id\":%d,\"path\":%s,\"file\":%s,\"folder\":%s,\"code\":%s,\"title\":%s,\"release\":%s,"
					L"\"actors\":%s,\"studio\":%s,\"label\":%s,\"series\":%s,\"tags\":%s,\"size\":%llu}",
					static_cast<int>(targets.size()), static_cast<LPCWSTR>(q(v.path)), static_cast<LPCWSTR>(q(v.FileName())),
					static_cast<LPCWSTR>(q(folder)), static_cast<LPCWSTR>(q(v.code)), static_cast<LPCWSTR>(q(v.title)),
					static_cast<LPCWSTR>(q(v.release)), static_cast<LPCWSTR>(Json::QuoteList(CVideoLibrary::SplitList(v.actors))),
					static_cast<LPCWSTR>(q(v.studio)), static_cast<LPCWSTR>(q(v.label)), static_cast<LPCWSTR>(q(v.series)),
					static_cast<LPCWSTR>(Json::QuoteList(CVideoLibrary::SplitList(v.tags))), v.size);
			}
			else
			{
				if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
					continue;
				const ActorInfo& a = m_lib.actors[idx];
				one.Format(L"{\"id\":%d,\"name\":%s,\"aliases\":%s,\"gender\":%s,\"birth\":%s,\"nationality\":%s,\"height\":%s,"
					L"\"bust\":%s,\"waist\":%s,\"hip\":%s,\"cup\":%s,\"debut\":%s,\"retire\":%s,\"urls\":%s,\"photo\":%s}",
					static_cast<int>(targets.size()), static_cast<LPCWSTR>(q(a.name)),
					static_cast<LPCWSTR>(Json::QuoteList(CVideoLibrary::SplitList(a.aliases))), static_cast<LPCWSTR>(q(a.gender)),
					static_cast<LPCWSTR>(q(a.birth)), static_cast<LPCWSTR>(q(a.nationality)), static_cast<LPCWSTR>(q(a.height)),
					static_cast<LPCWSTR>(q(a.bust)), static_cast<LPCWSTR>(q(a.waist)), static_cast<LPCWSTR>(q(a.hip)),
					static_cast<LPCWSTR>(q(a.cup)), static_cast<LPCWSTR>(q(a.debut)), static_cast<LPCWSTR>(q(a.retire)),
					static_cast<LPCWSTR>(Json::QuoteList(CVideoLibrary::SplitUrls(a.urls))), static_cast<LPCWSTR>(q(a.photo)));
			}
			if (!targets.empty())
				req += L",";
			req += one;
			targets.push_back(idx);
			targetKeys.push_back(isVideo ? m_lib.items[idx].path : m_lib.actors[idx].name);
		}
		req += L"]";
		if (targets.empty())
		{
			AfxMessageBox(L"플러그인에 보낼 항목이 없습니다. (연결되지 않은 이동식 디스크의 영상은 보낼 수 없음)", MB_ICONINFORMATION);
			return;
		}
	}
	else
	{
		CString lib;
		lib.Format(L",\"library\":{\"videos\":%d,\"actors\":%d,\"studios\":%d,\"tags\":%d}",
			static_cast<int>(m_lib.items.size()), static_cast<int>(m_lib.actors.size()),
			static_cast<int>(m_lib.studios.size()), static_cast<int>(m_lib.tagInfos.size()));
		req += lib;
	}
	req += L"}";

	// 결과 처리: 한 편씩 바로 적용 ({"item":..} 줄이 올 때마다 - 첫 결과의 고르기 창에서 [나머지에도 같은 항목 적용] 하면
	// 다음 것부터는 창 없이 따라감, 그동안 플러그인은 계속 다음 것을 받음). 예전 방식(끝에 "items" 한꺼번에)도 처리
	int applied = 0, empty = 0, offered = 0, processed = 0;
	std::set<int> doneIds;   // 처리한 요청 id (끝 결과의 "items" 와 겹치지 않게)
	PluginPickState pick;   // 채울 항목 고르기: 플러그인별 기억 · [나머지에도 같은 항목 적용]
	pick.pluginId = p.id;
	pick.pluginName = p.name;
	pick.LoadRemembered();
	// 결과의 이미지 ("cover" = 영상 커버, "photo" = 배우 사진): 로컬 파일 경로(상대 경로 = 플러그인 폴더 기준) 또는 http(s) 주소 (여기서 받음)
	int imgSeq = 0;
	auto fetchImage = [&](const Json::Value& r) -> CString
	{
		CString src = r.Text(isVideo ? L"cover" : L"photo");
		if (src.IsEmpty())
			src = r.Text(L"image");
		if (src.IsEmpty())
			return CString();
		if (src.Left(7).CompareNoCase(L"http://") == 0 || src.Left(8).CompareNoCase(L"https://") == 0)
		{
			std::vector<BYTE> data;
			CString ct;
			if (!Web::HttpGet(src, data, &ct, nullptr, 30 * 1024 * 1024) || data.empty())
				return CString();
			ct.MakeLower();
			CString ext = L".jpg";
			if (ct.Find(L"png") >= 0) ext = L".png";
			else if (ct.Find(L"webp") >= 0) ext = L".webp";
			else if (ct.Find(L"gif") >= 0) ext = L".gif";
			else if (ct.Find(L"bmp") >= 0) ext = L".bmp";
			else if (ct.Find(L"jpeg") < 0 && ct.Find(L"jpg") < 0)
			{
				CString path = src;
				const int qm = path.FindOneOf(L"?#");
				if (qm > 0) path = path.Left(qm);
				CString e = ::PathFindExtensionW(path);
				e.MakeLower();
				if (e == L".png" || e == L".webp" || e == L".gif" || e == L".bmp" || e == L".jpeg") ext = e;
			}
			CString file;
			file.Format(L"%s\\url_%d%s", static_cast<LPCWSTR>(tempDir), ++imgSeq, static_cast<LPCWSTR>(ext));
			CFile out;
			if (!out.Open(file, CFile::modeCreate | CFile::modeWrite | CFile::typeBinary))
				return CString();
			out.Write(data.data(), static_cast<UINT>(data.size()));
			out.Close();
			src = file;
		}
		else if (::PathIsRelativeW(src))
			src = p.dir + L"\\" + src;
		CImage test;
		if (!::PathFileExistsW(src) || !LoadImageFile(test, src) || test.IsNull())
			return CString();   // 이미지가 아님
		return src;
	};
	// 결과 한 편 적용 (false = [취소] 로 그만)
	auto applyOne = [&](const Json::Value& r) -> bool
	{
		if (pick.stop)
			return false;
		pick.remaining = (std::max)(0, static_cast<int>(targets.size()) - processed - 1);   // [나머지 n개에도 같은 항목 적용]
		++processed;
		pick.applied = false;
		pick.imagePath.Empty();
		if (!r.IsObject())
			return true;
		// 어느 요청 항목의 결과인지: id → path(영상) / name(배우)
		int idx = -1;
		if (r.Get(L"id"))
		{
			const int id = static_cast<int>(r.Number(L"id", -1));
			doneIds.insert(id);
			if (id >= 0 && id < static_cast<int>(targets.size()))
				idx = targets[id];
		}
		if (isVideo)
		{
			const CString path = r.Text(L"path");
			if (idx >= 0 && idx < static_cast<int>(m_lib.items.size()) && !path.IsEmpty() && m_lib.items[idx].path.CompareNoCase(path) != 0)
				idx = -1;   // id 와 경로가 다르면 경로를 믿음
			if (idx < 0 && !path.IsEmpty())
				for (int t : targets)
					if (t >= 0 && t < static_cast<int>(m_lib.items.size()) && m_lib.items[t].path.CompareNoCase(path) == 0) { idx = t; break; }
			if (idx < 0 && targets.size() == 1 && !r.Get(L"id"))
				idx = targets[0];
			if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
				return true;
			// 결과 → "항목: 값" (붙여넣기 해석 결과와 같은 형식) → [웹페이지 내용 붙여넣기] 와 같은 연결 · 확인 창
			CString info;
			auto add = [&info](LPCWSTR k, const CString& v) { CString t = v; t.Trim(); if (t.IsEmpty()) return; info += k; info += L": "; info += t; info += L"\r\n"; };
			add(L"품번", r.Text(L"code"));
			add(L"제목", r.Text(L"title"));
			add(L"발매일", r.Text(L"release"));
			add(L"배우", CVideoLibrary::JoinList(r.List(L"actors")));
			add(L"제작사", r.Text(L"studio"));
			add(L"레이블", r.Text(L"label"));
			add(L"시리즈", r.Text(L"series"));
			add(L"태그", CVideoLibrary::JoinList(r.List(L"tags")));
			const CString raw = r.Text(L"text");   // 사이트 화면 글 그대로 (붙여넣기처럼 해석)
			if (!raw.IsEmpty())
				info += CVideoLibrary::ParsePastedVideoText(raw);
			pick.imagePath = fetchImage(r);
			if (info.IsEmpty() && pick.imagePath.IsEmpty())
			{
				++empty;
				return true;
			}
			PasteVideoInfoText(idx, info, true, &pick);
			++offered;
			if (pick.applied)
				++applied;
		}
		else if (isActor)
		{
			const CString nm = r.Text(L"name");
			if (r.Get(L"id"))
			{
				const int id = static_cast<int>(r.Number(L"id", -1));
				idx = (id >= 0 && id < static_cast<int>(targetKeys.size())) ? m_lib.FindActor(targetKeys[id]) : -1;
			}
			else if (targets.size() == 1)
				idx = m_lib.FindActor(targetKeys[0]);
			if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
				return true;
			CString info;
			auto add = [&info](LPCWSTR k, const CString& v) { CString t = v; t.Trim(); if (t.IsEmpty()) return; info += k; info += L": "; info += t; info += L"\r\n"; };
			add(L"이름", nm);
			{
				// 다른 이름: 사이트처럼 오래된 이름부터 (ApplyActorText 가 뒤집어 최근 이름부터)
				CString al;
				for (const CString& s : r.List(L"aliases"))
					al += (al.IsEmpty() ? CString() : CString(L" ")) + L"#" + s;
				add(L"다른이름", al);
			}
			add(L"성별", r.Text(L"gender"));
			add(L"생년월일", r.Text(L"birth"));
			add(L"국적", r.Text(L"nationality"));
			add(L"키", r.Text(L"height"));
			{
				const CString b = r.Text(L"bust"), w = r.Text(L"waist"), h = r.Text(L"hip");
				if (!b.IsEmpty() || !w.IsEmpty() || !h.IsEmpty())
				{
					CString m;
					m.Format(L"B%s / W%s / H%s", static_cast<LPCWSTR>(b), static_cast<LPCWSTR>(w), static_cast<LPCWSTR>(h));
					add(L"치수", m);
				}
			}
			add(L"컵", r.Text(L"cup"));
			add(L"데뷔", r.Text(L"debut"));
			add(L"은퇴", r.Text(L"retire"));
			for (const CString& u : r.List(L"urls"))
				add(L"URL", u);
			{
				// 메모: 한 줄로 (줄바꿈은 공백)
				CString memo = r.Text(L"memo");
				memo.Replace(L"\r\n", L" ");
				memo.Replace(L'\r', L' ');
				memo.Replace(L'\n', L' ');
				add(L"메모", memo);
			}
			const CString raw = r.Text(L"text");   // 프로필 화면 글 그대로 (붙여넣기처럼 해석)
			if (!raw.IsEmpty())
				info += CVideoLibrary::ParsePastedActorText(raw);
			pick.imagePath = fetchImage(r);
			if (info.IsEmpty() && pick.imagePath.IsEmpty())
			{
				++empty;
				return true;
			}
			PasteActorInfoText(idx, info, &pick);
			++offered;
			if (pick.applied)
				++applied;
		}
		return !pick.stop;
	};

	CPluginRunDlg run(p, req, this);
	run.m_total = static_cast<int>(targets.size());
	if (isVideo || isActor)
	{
		run.m_onItem = [&](const CString& line) -> bool
		{
			Json::Value v;
			if (!Json::Parse(line, v) || !v.IsObject())
				return true;
			const Json::Value* item = v.Get(L"item");
			return (item && item->IsObject()) ? applyOne(*item) : true;
		};
	}
	const INT_PTR runResult = run.DoModal();
	CString message;
	if (runResult == IDOK)
	{
		Json::Value res;
		if (!Json::Parse(run.m_resultJson, res) || !res.IsObject())
			AfxMessageBox(L"플러그인 결과를 읽지 못했습니다.", MB_ICONWARNING);
		else
		{
			message = res.Text(L"message");
			if (const Json::Value* list = res.Get(L"items"))   // 예전 방식: 끝에 한꺼번에 (한 편씩 받은 것은 건너뜀)
			{
				for (const Json::Value& r : list->arr)
				{
					if (pick.stop)
						break;
					if (r.IsObject() && r.Get(L"id") && doneIds.count(static_cast<int>(r.Number(L"id", -1))))
						continue;
					applyOne(r);
				}
			}
		}
	}
	CString summary;
	if (offered > 1 || (runResult != IDOK && offered > 0))
		summary.Format(L"플러그인 결과 %d개 중 %d개를 적용했습니다.%s", offered, applied,
			(runResult != IDOK || pick.stop) ? L" (도중에 그만둠)" : L"");
	if (!message.IsEmpty())
		AfxMessageBox(summary.IsEmpty() ? message : summary + L"\n\n" + message, MB_ICONINFORMATION);
	else if (!summary.IsEmpty())
		AfxMessageBox(summary, MB_ICONINFORMATION);
	else if (runResult == IDOK && (isVideo || isActor) && offered == 0)
		AfxMessageBox(L"플러그인 결과에 적용할 정보가 없습니다.", MB_ICONINFORMATION);
	(void)empty;
	clearTemp();   // 이미지는 적용할 때 영상 폴더 · DB 폴더로 복사했음
}

void CRuliTissueDlg::OnVideoTextInfo()
{
	CommitDetails();   // 편집 중인 내용 먼저 저장
	const int idx = m_curItem;
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()) || IsItemOffline(idx))
		return;
	const VideoItem& cur = m_lib.items[idx];
	CTextInfoDlg dlg(L"텍스트로 정보 입력 - " + cur.FileName(),
		L"정보 txt 와 같은 \"항목: 값\" 형식입니다 (스캔 때 읽는 규칙과 같음). 입력한 내용으로 바뀌고, 지운 항목은 비워집니다.\r\n"
		L"항목: 품번 · 제목 · 발매일 · 별점 · 배우(출연) · 참여 별칭 · 제작사 · 레이블 · 시리즈 · 태그(장르) · 물방울  (목록은 쉼표 · / · # 로 구분)",
		CVideoLibrary::VideoInfoText(cur), this);
	if (dlg.DoModal() != IDOK)
		return;
	ApplyTextToVideo(idx, dlg.m_text);
}

void CRuliTissueDlg::OnVideoPasteInfo()
{
	CommitDetails();   // 편집 중인 내용 먼저 저장
	const int idx = m_curItem;
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()) || IsItemOffline(idx))
		return;
	const CString fileName = m_lib.items[idx].FileName();

	// 1단계: 사이트 화면을 복사한 글자를 그대로 붙여넣기 (정보 txt 와는 연동하지 않음)
	CTextInfoDlg dlg(L"웹페이지 내용 붙여넣기 - " + fileName,
		L"작품 사이트 화면을 드래그해 복사(Ctrl+C)한 뒤 여기에 붙여넣으세요(Ctrl+V). 정보 txt 파일과는 연동되지 않습니다.\r\n"
		L"출시 / 출연 / 제작사 / 레이블 / 장르, 品番 / 発売日 / 出演者 / メーカー / レーベル / ジャンル 같은 항목을 찾아 읽습니다.",
		CString(), this);
	dlg.m_pasteButton = true;   // [공백라인 제거]
	if (dlg.DoModal() != IDOK)
		return;
	PasteVideoInfoText(idx, dlg.m_text);
}

void CRuliTissueDlg::PasteVideoInfoText(int idx, const CString& pasted, bool parsed, PluginPickState* pick)
{
	// 웹페이지 붙여넣기 2단계부터: 붙여넣은 글 해석 → 연결 창들 → 확인 창 → 적용 ([웹페이지 내용 붙여넣기] · 텍스트 파일 끌어다 놓기)
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()) || IsItemOffline(idx))
		return;
	const CString fileName = m_lib.items[idx].FileName();
	const CString info = parsed ? pasted : CVideoLibrary::ParsePastedVideoText(pasted);   // 플러그인 결과는 이미 "항목: 값"
	if (info.IsEmpty() && !(pick && !pick->imagePath.IsEmpty()))   // 플러그인이 이미지만 준 경우는 계속
	{
		AfxMessageBox(L"붙여넣은 내용에서 영상 정보를 찾지 못했습니다.", MB_ICONINFORMATION);
		return;
	}

	// 읽어낸 항목만 기존 정보에 덮어쓰기 (없는 항목은 그대로 유지)
	VideoItem fetched;
	std::vector<CString> webTags;   // 붙여넣은 태그 (목록 이름으로 바꾸기 전)
	m_lib.ApplyVideoText(fetched, info, &webTags);
	VideoItem merged = m_lib.items[idx];
	if (!fetched.code.IsEmpty())    merged.code = fetched.code;
	if (!fetched.title.IsEmpty())   merged.title = fetched.title;
	if (!fetched.release.IsEmpty()) merged.release = fetched.release;
	if (!fetched.actors.IsEmpty())
	{
		// 출연: 붙여넣은 "출연" 의 배우만 (기존 배우는 바꿈), 등록된 배우의 과거 이름(다른 이름)으로 적혀 있으면 참여 별칭 = 그 과거 이름
		//  - 이름 판단: 대표 이름 그대로 → 다른 이름 그대로 → 언어별로 대표 이름과 같음 → 언어별로 다른 이름과 같음 (앞쪽 우선)
		//  - 지금 영상 배우와 연결 안 되는 붙여넣은 배우가 있으면 연결 창 (왼쪽 = 붙여넣은 출연, 오른쪽 = 지금 배우)
		//  - 연결된 배우(같은 배우로 판단된 것 포함)는 기존 이름 + 붙여넣은 이름을 조립 → "한글이름(영어이름, 일본어이름)" (언어마다 기존 표기 우선)
		auto addUnique = [](std::vector<CString>& v, const CString& s)
		{
			for (const CString& e : v)
				if (e.CompareNoCase(s) == 0) return;
			v.push_back(s);
		};
		// 붙여넣은 그대로의 출연 이름 (ApplyVideoText 가 대표 이름으로 바꾸기 전) - 확인 글자의 "배우:" 줄
		std::vector<CString> rawCast;
		{
			int pos = 0;
			while (pos <= info.GetLength())
			{
				int nl = info.Find(L'\n', pos);
				if (nl < 0) nl = info.GetLength();
				CString line = info.Mid(pos, nl - pos);
				pos = nl + 1;
				line.Trim();
				if (line.Left(3) == L"배우:")
				{
					rawCast = CVideoLibrary::SplitList(line.Mid(3));
					break;
				}
			}
			if (rawCast.empty())
				rawCast = CVideoLibrary::SplitList(fetched.actors);
		}
		// 이름 → 등록된 배우 (ai) + 과거 이름으로 적혔으면 그 다른 이름
		auto resolve = [this](const CString& n, int& ai, CString& alias)
		{
			ai = -1;
			alias.Empty();
			for (size_t i = 0; i < m_lib.actors.size() && ai < 0; ++i)
			{
				const ActorInfo& a = m_lib.actors[i];
				if (a.name.CompareNoCase(n) == 0) { ai = static_cast<int>(i); break; }
				for (const CString& al : CVideoLibrary::SplitList(a.aliases))
					if (al.CompareNoCase(n) == 0) { ai = static_cast<int>(i); alias = al; break; }
			}
			for (size_t i = 0; i < m_lib.actors.size() && ai < 0; ++i)
				if (CVideoLibrary::SameNameByLang(m_lib.actors[i].name, n)) ai = static_cast<int>(i);
			for (size_t i = 0; i < m_lib.actors.size() && ai < 0; ++i)
				for (const CString& al : CVideoLibrary::SplitList(m_lib.actors[i].aliases))
					if (CVideoLibrary::SameNameByLang(al, n)) { ai = static_cast<int>(i); alias = al; break; }
		};
		struct CastItem { CString raw; int ai = -1; CString disp; };   // disp = 이 작품에서 쓴 이름 (과거 이름이면 과거 이름)
		std::vector<CastItem> web, cur;
		for (const CString& n : rawCast)
		{
			CastItem w;
			w.raw = n;
			CString alias;
			resolve(n, w.ai, alias);
			w.disp = (w.ai < 0) ? n : (alias.IsEmpty() ? m_lib.actors[w.ai].name : alias);
			bool dup = false;
			for (const CastItem& e : web)
				if (e.disp.CompareNoCase(w.disp) == 0 || e.raw.CompareNoCase(w.raw) == 0) { dup = true; break; }
			if (!dup)
				web.push_back(w);
		}
		{
			const VideoItem& v = m_lib.items[idx];
			const std::vector<CString> credited = CVideoLibrary::SplitList(v.actorAliases);
			for (const CString& n : CVideoLibrary::SplitList(v.actors))
			{
				CastItem c;
				c.raw = n;
				c.ai = m_lib.FindActorByAnyName(n);
				c.disp = n;
				if (c.ai >= 0)
				{
					c.disp = m_lib.actors[c.ai].name;
					for (const CString& cr : credited)
						if (m_lib.FindActorByAnyName(cr) == c.ai && cr.CompareNoCase(m_lib.actors[c.ai].name) != 0) { c.disp = cr; break; }
				}
				bool dup = false;
				for (const CastItem& e : cur)
					if (e.disp.CompareNoCase(c.disp) == 0) { dup = true; break; }
				if (!dup)
					cur.push_back(c);
			}
		}
		auto sameCast = [](const CastItem& w, const CastItem& c)
		{
			if (w.ai >= 0 || c.ai >= 0)
				return w.ai == c.ai;
			return w.raw.CompareNoCase(c.raw) == 0 || CVideoLibrary::SameNameByLang(w.raw, c.raw);
		};
		// 붙여넣은 배우마다 연결된 지금 배우 (cur 번호, -1 = 없음), 추가 여부 / 지금 배우마다 유지 여부
		std::vector<int> linkOf(web.size(), -1);
		std::vector<bool> addWeb(web.size(), true), keepCur(cur.size(), false);
		bool anyUnlinked = false;
		for (size_t i = 0; i < web.size(); ++i)
		{
			for (size_t j = 0; j < cur.size(); ++j)
				if (sameCast(web[i], cur[j])) { linkOf[i] = static_cast<int>(j); break; }
			if (linkOf[i] < 0) anyUnlinked = true;
		}
		if (!cur.empty() && anyUnlinked)
		{
			std::vector<CString> curDisp, webDisp, autoLink;
			std::vector<bool> addDefault;
			for (const CastItem& c : cur) curDisp.push_back(c.disp);
			for (size_t i = 0; i < web.size(); ++i)
			{
				webDisp.push_back(web[i].raw);
				autoLink.push_back(linkOf[i] >= 0 ? cur[linkOf[i]].disp : CString());
				addDefault.push_back(true);
			}
			CTagLinkDlg link(curDisp, webDisp, autoLink, addDefault, this);
			link.m_caption = L"출연 배우 연결";
			link.m_guide = L"붙여넣은 출연 배우(왼쪽)를 지금 영상의 배우(오른쪽)와 연결하세요. 연결하면 같은 배우로 보고 기존 이름과 붙여넣은 이름을 조립해 \"한글이름(영어이름, 일본어이름)\" 으로 저장합니다. "
				L"연결 안 된 왼쪽 칩 = 추가 ↔ 무시, 연결 안 된 오른쪽 칩 = 지움 ↔ 유지 (누르면 전환).";
			link.m_headCur = L"지금 배우";
			link.m_headWeb = L"붙여넣은 출연";
			link.m_keepDefault.assign(cur.size(), false);
			if (link.DoModal() != IDOK)
				return;   // 취소: 붙여넣기 전체 취소
			for (size_t i = 0; i < web.size() && i < link.m_result.size(); ++i)
			{
				const CTagLinkDlg::Result& r = link.m_result[i];
				linkOf[i] = -1;
				for (size_t j = 0; j < cur.size() && !r.linked.IsEmpty(); ++j)
					if (cur[j].disp == r.linked) { linkOf[i] = static_cast<int>(j); break; }
				addWeb[i] = r.addNew;
			}
			for (size_t j = 0; j < cur.size(); ++j)
				for (const CString& k : link.m_keepTags)
					if (k == cur[j].disp) { keepCur[j] = true; break; }
		}
		// 이름 조립: 기존 이름(대표 이름 또는 그 작품의 과거 이름) + 붙여넣은 이름 → 배우 목록 · 영상들의 이름도 바꿈
		bool libChanged = false;
		auto compose = [&](int ai, const CString& target, const CString& raw) -> CString
		{
			const CString full = CVideoLibrary::ComposeFullName(target, raw);
			if (full == target)
				return target;
			if (ai < 0)
				return full;   // 등록 안 된 배우: 조립한 이름 그대로 (저장할 때 배우 목록에 추가)
			const int other = m_lib.FindActorByAnyName(full);
			if (other >= 0 && other != ai)
				return target;   // 다른 배우가 이미 그 이름을 씀
			ActorInfo& a = m_lib.actors[ai];
			if (a.name.CompareNoCase(target) == 0)
			{
				m_lib.RenameActorInVideos(a.name, full);
				a.name = full;
			}
			else
			{
				// 과거 이름(다른 이름)을 조립한 이름으로: 배우의 다른 이름 + 영상들의 참여 별칭
				std::vector<CString> al = CVideoLibrary::SplitList(a.aliases);
				for (CString& e : al)
					if (e.CompareNoCase(target) == 0) e = full;
				a.aliases = CVideoLibrary::JoinList(al);
				for (VideoItem& v : m_lib.items)
				{
					std::vector<CString> cr = CVideoLibrary::SplitList(v.actorAliases);
					bool hit = false;
					for (CString& e : cr)
						if (e.CompareNoCase(target) == 0) { e = full; hit = true; }
					if (hit)
						v.actorAliases = CVideoLibrary::JoinList(cr);
				}
			}
			libChanged = true;
			return full;
		};
		std::vector<CString> names;
		std::vector<bool> curUsed(cur.size(), false);
		for (size_t i = 0; i < web.size(); ++i)
		{
			if (linkOf[i] >= 0)
			{
				CastItem& c = cur[linkOf[i]];
				const CString target = c.disp;
				c.disp = compose(c.ai, target, web[i].raw);
				curUsed[linkOf[i]] = true;
				addUnique(names, c.disp);
			}
			else if (addWeb[i])
				addUnique(names, compose(web[i].ai, web[i].disp, web[i].raw));
		}
		for (size_t j = 0; j < cur.size(); ++j)
			if (!curUsed[j] && keepCur[j])
				addUnique(names, cur[j].disp);
		if (libChanged)
		{
			if (!m_lib.Save())
				AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
			MarkCategoriesDirty();
		}
		// 확인 창의 "배우:" 에는 이 작품에서 쓴 이름 그대로 (과거 이름이면 과거 이름) → 적용할 때 배우 이름 + 참여 별칭으로 정리됨
		merged.actors = CVideoLibrary::JoinList(names);
		merged.actorAliases.Empty();   // 참여 별칭은 "배우:" 의 과거 이름으로 정해짐 (따로 적지 않음)
	}
	// 제작사 · 레이블: 이미 설정된 값과 다른 값을 붙여넣으면 연결 창 (왼쪽 = 붙여넣은 값, 오른쪽 = 지금 값)
	//  - 연결 = 같은 제작사 · 레이블 → 지금 값 유지 + 붙여넣은 이름을 그 항목의 서브이름으로 (다음부터 자동으로 같은 것)
	//  - 연결 안 된 붙여넣은 값: 처음 "추가" = 그 종류(제작사 / 레이블)의 값을 붙여넣은 값으로 바꿈, "무시" = 안 바꿈
	//  - 연결 안 된 지금 값: 같은 종류의 붙여넣은 값이 있으면 처음 "지움", 없으면 처음 "유지"
	bool studioLinkDone = false;
	{
		CString curStudio = merged.studio, curLabel = merged.label;
		curStudio.Trim();
		curLabel.Trim();
		auto sameStudio = [this](const CString& a, const CString& b)
		{
			if (a.CompareNoCase(b) == 0) return true;
			const int x = m_lib.FindStudioLoose(a), y = m_lib.FindStudioLoose(b);
			return x >= 0 && x == y;
		};
		auto sameLabel = [this](const CString& a, const CString& b)   // 레이블은 품번 DB 의 레이블명 · 다른 이름에서만 찾음
		{
			if (a.CompareNoCase(b) == 0) return true;
			int ao = -1, ai = -1, as = -1, bo = -1, bi = -1, bs = -1;
			return m_lib.FindCodeLabel(a, ao, ai, &as) && m_lib.FindCodeLabel(b, bo, bi, &bs) && ao == bo && ai == bi &&
			       (as == bs || as < 0 || bs < 0);   // 복합 레이블은 같은 레이블끼리만 (다른 이름은 항목 전체)
		};
		const bool conflict = (!fetched.studio.IsEmpty() && !curStudio.IsEmpty() && !sameStudio(fetched.studio, curStudio)) ||
		                      (!fetched.label.IsEmpty() && !curLabel.IsEmpty() && !sameLabel(fetched.label, curLabel));
		if (conflict)
		{
			struct Item { int kind; CString name; CString disp; };   // kind 0 = 제작사, 1 = 레이블
			auto disp = [](int kind, const CString& n) { return CString(kind == 0 ? L"제작사: " : L"레이블: ") + n; };
			std::vector<Item> web, cur;
			if (!fetched.studio.IsEmpty()) web.push_back({ 0, fetched.studio, disp(0, fetched.studio) });
			if (!fetched.label.IsEmpty())  web.push_back({ 1, fetched.label, disp(1, fetched.label) });
			if (!curStudio.IsEmpty())      cur.push_back({ 0, curStudio, disp(0, curStudio) });
			if (!curLabel.IsEmpty())       cur.push_back({ 1, curLabel, disp(1, curLabel) });
			auto sameItem = [&](const Item& w, const Item& c)   // 같은 항목인지: 제작사는 제작사끼리, 레이블은 레이블끼리만 (이름이 같아도 종류가 다르면 다른 항목)
			{
				if (w.kind != c.kind) return false;
				return (c.kind == 0) ? sameStudio(w.name, c.name) : sameLabel(w.name, c.name);
			};
			std::vector<CString> curDisp, webDisp, autoLink;
			std::vector<bool> addDefault, keepDefault;
			for (const Item& c : cur) curDisp.push_back(c.disp);
			for (const Item& w : web)
			{
				webDisp.push_back(w.disp);
				CString link;
				for (const Item& c : cur)
					if (sameItem(w, c)) { link = c.disp; break; }
				autoLink.push_back(link);
				addDefault.push_back(link.IsEmpty());
			}
			for (const Item& c : cur)
			{
				bool linked = false, sameKindWeb = false;
				for (size_t i = 0; i < web.size(); ++i)
				{
					if (autoLink[i] == c.disp) linked = true;
					if (web[i].kind == c.kind && autoLink[i].IsEmpty()) sameKindWeb = true;
				}
				keepDefault.push_back(linked || !sameKindWeb);
			}
			CTagLinkDlg link(curDisp, webDisp, autoLink, addDefault, this);
			link.m_caption = L"제작사 · 레이블 연결";
			link.m_guide = L"붙여넣은 제작사 · 레이블(왼쪽)을 지금 영상에 설정된 값(오른쪽)과 연결하세요. 연결하면 지금 값을 유지하고 붙여넣은 이름을 그 항목의 서브이름으로 저장합니다(다음부터 자동으로 같은 것). "
				L"연결 안 된 왼쪽 칩 = 추가(그 종류의 값을 바꿈) ↔ 무시, 연결 안 된 오른쪽 칩 = 지움 ↔ 유지 (누르면 전환).";
			link.m_headCur = L"지금 값";
			link.m_headWeb = L"붙여넣은 값";
			link.m_keepDefault = keepDefault;
			if (link.DoModal() != IDOK)
				return;   // 취소: 붙여넣기 전체 취소
			auto keptCur = [&](const Item& c)
			{
				for (const CString& k : link.m_keepTags)
					if (k == c.disp) return true;
				return false;
			};
			CString newStudio, newLabel;
			for (const Item& c : cur)
				if (keptCur(c)) (c.kind == 0 ? newStudio : newLabel) = c.name;
			bool aliasChanged = false;
			for (size_t i = 0; i < web.size() && i < link.m_result.size(); ++i)
			{
				const CTagLinkDlg::Result& r = link.m_result[i];
				const Item& w = web[i];
				if (!r.linked.IsEmpty())
				{
					// 연결: 붙여넣은 이름 → 그 항목의 서브이름 (이미 같은 항목으로 찾아지면 그대로)
					for (const Item& c : cur)
					{
						if (c.disp != r.linked || sameItem(w, c))
							continue;
						if (w.kind != c.kind)
							continue;   // 제작사 ↔ 레이블 끼리 연결은 이름 저장 안 함
						if (c.kind == 1)
						{
							// 레이블: 품번 DB 항목의 "다른 이름" 에 붙여넣은 이름 추가
							int lo = -1, lx = -1;
							if (m_lib.FindCodeLabel(c.name, lo, lx) && m_lib.AddCodeLabelAltName(lo, lx, w.name))
								aliasChanged = true;
							continue;
						}
						const int n = m_lib.FindStudioLoose(c.name);
						if (n < 0)
							continue;   // 목록에 없는 이름
						NamedInfo& t = m_lib.studios[n];
						bool dup = false;
						for (const CString& e : CVideoLibrary::SplitLines(t.subName))
							if (e.CompareNoCase(w.name) == 0) { dup = true; break; }
						if (!dup && w.name.CompareNoCase(t.name) != 0)
						{
							t.subName.Trim();
							t.subName += (t.subName.IsEmpty() ? CString() : CString(L"\n")) + w.name;
							aliasChanged = true;
						}
					}
				}
				else if (r.addNew)
					(w.kind == 0 ? newStudio : newLabel) = w.name;   // 그 종류의 값을 붙여넣은 값으로
			}
			if (!sameStudio(newStudio, curStudio))
				merged.series = fetched.series;   // 제작사가 바뀌면 시리즈도 붙여넣은 값 (없으면 비움)
			else if (!fetched.series.IsEmpty())
				merged.series = fetched.series;
			merged.studio = newStudio;
			merged.label = newLabel;
			if (aliasChanged)
			{
				if (!m_lib.Save())
					AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
				MarkCategoriesDirty();
			}
			studioLinkDone = true;
		}
	}
	if (!studioLinkDone)
	{
		if (!fetched.studio.IsEmpty())
		{
			if (fetched.studio != merged.studio)
			{
				merged.label = fetched.label;   // 스튜디오가 바뀌면 예전 레이블 · 시리즈는 버림
				merged.series = fetched.series;
			}
			merged.studio = fetched.studio;
		}
		if (!fetched.label.IsEmpty())   merged.label = fetched.label;
		if (!fetched.series.IsEmpty())  merged.series = fetched.series;
	}
	if (!fetched.tags.IsEmpty())    merged.tags = fetched.tags;
	if (!fetched.seriesTitle.IsEmpty()) merged.seriesTitle = fetched.seriesTitle;   // 웹페이지의 "시리즈"(이름) → 상세 아래 [시리즈] 칸

	// 태그 연결: 붙여넣은 태그 중 현재 영상 태그에 없는 것이 있으면 현재 태그와 연결하는 창 (연결한 이름은 그 태그의 다른 이름으로)
	//  - 영상 태그 = 현재 태그 + 추가로 고른 붙여넣은 태그 (병합), 현재 태그가 없으면 예전처럼 붙여넣은 태그 그대로
	const std::vector<CString> curTags = CVideoLibrary::SplitList(m_lib.items[idx].tags);
	if (!webTags.empty() && !curTags.empty())
	{
		auto resolved = [this](const CString& t)   // DB 태그 이름 (없으면 그대로)
		{
			const int n = m_lib.FindNamed(LIST_TAG, t);
			return n >= 0 ? m_lib.tagInfos[n].name : t;
		};
		auto findCur = [&curTags, &resolved](const CString& t) -> CString   // 현재 태그 중 같은 태그
		{
			const CString r = resolved(t);
			for (const CString& c : curTags)
				if (c.CompareNoCase(t) == 0 || c.CompareNoCase(r) == 0 || resolved(c).CompareNoCase(r) == 0)
					return c;
			return CString();
		};
		std::vector<CString> autoLink;
		std::vector<bool> addDefault;
		bool anyUnlinked = false;
		std::vector<bool> curLinked(curTags.size(), false);
		for (const CString& w : webTags)
		{
			const CString cur = findCur(w);   // 같은 태그로 확인된 것만 처음부터 연결
			autoLink.push_back(cur);
			addDefault.push_back(cur.IsEmpty());   // 연결 안 된 붙여넣은 태그는 무조건 추가 상태로 시작
			if (cur.IsEmpty())
				anyUnlinked = true;
			for (size_t c = 0; c < curTags.size(); ++c)
				if (!cur.IsEmpty() && curTags[c].CompareNoCase(cur) == 0)
					curLinked[c] = true;
		}
		for (bool l : curLinked)
			if (!l)
				anyUnlinked = true;   // 연결 안 된 현재 태그 (처음에 지움 상태) 도 창에서 확인
		std::vector<CString> out = curTags;   // 모두 연결됨 (창 없음): 현재 태그 그대로
		if (anyUnlinked)
		{
			CTagLinkDlg link(curTags, webTags, autoLink, addDefault, this);
			if (link.DoModal() != IDOK)
				return;   // 취소: 붙여넣기 전체 취소
			out = link.m_keepTags;   // 현재 태그 중 연결된 것 + 유지로 바꾼 것만 (나머지는 지움)
			// 1) 연결 결과 정리: 다른 이름 추가 / 태그 병합 / 영상에 추가
			std::vector<std::pair<CString, CString>> aliasList;   // (현재 태그, 그 태그의 다른 이름으로 넣을 웹 이름) - 웹 이름이 아직 어느 태그도 아님
			std::vector<std::pair<CString, CString>> mergeList;   // (지울 현재 태그, 남길 태그 = 웹 이름이 이미 가리키는 태그) - 왼쪽 기준 병합
			for (const CTagLinkDlg::Result& r : link.m_result)
			{
				if (!r.linked.IsEmpty())
				{
					CString web = r.web;
					web.Trim();
					if (web.IsEmpty() || web.CompareNoCase(r.linked) == 0)
						continue;   // 같은 이름
					const int n = m_lib.FindNamed(LIST_TAG, r.linked);
					const int wn = m_lib.FindNamed(LIST_TAG, web);
					if (wn >= 0 && wn == n)
						continue;   // 이미 같은 태그 (이름 · 다른 이름 · 영어 · 일본어 이름)
					if (wn >= 0)
					{
						// 웹 이름이 이미 다른 태그 → 왼쪽(웹) 태그 기준으로 병합, 오른쪽 태그 이름은 다른 이름으로
						const CString srcName = (n >= 0) ? m_lib.tagInfos[n].name : r.linked;
						const CString dstName = m_lib.tagInfos[wn].name;
						if (std::find_if(mergeList.begin(), mergeList.end(), [&](const auto& m) { return m.first.CompareNoCase(srcName) == 0; }) == mergeList.end())
							mergeList.push_back({ srcName, dstName });
					}
					else
						aliasList.push_back({ r.linked, web });   // 웹 이름 → 오른쪽 태그의 다른 이름
					continue;
				}
				if (!r.addNew)
					continue;   // 무시
				const CString name = resolved(r.web);
				if (std::find_if(out.begin(), out.end(), [&](const CString& o) { return o.CompareNoCase(name) == 0 || resolved(o).CompareNoCase(name) == 0; }) == out.end())
					out.push_back(name);
			}
			// 2) 병합은 다른 영상의 태그도 바꾸므로 한 번 확인
			if (!mergeList.empty())
			{
				const std::map<CString, int> counts = m_lib.CountNamed(LIST_TAG);
				CString msg = L"연결한 태그 중 이미 있는 태그가 있어 왼쪽(붙여넣은) 태그 기준으로 병합합니다.\n\n";
				for (const auto& m : mergeList)
				{
					CString key = m.first;
					key.MakeLower();
					auto it = counts.find(key);
					CString line;
					line.Format(L"  '%s' → '%s'  (동영상 %d개)\n", static_cast<LPCWSTR>(m.first), static_cast<LPCWSTR>(m.second), it != counts.end() ? it->second : 0);
					msg += line;
				}
				msg += L"\n오른쪽 태그는 모든 동영상에서 왼쪽 태그로 바뀌고, 이름은 왼쪽 태그의 다른 이름으로 들어간 뒤 태그 목록에서 삭제됩니다. 병합할까요?\n(아니요: 병합하지 않고 연결만 유지)";
				if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION) != IDYES)
					mergeList.clear();
			}
			bool libChanged = false;
			auto addSub = [](NamedInfo& t, const CString& name)   // 다른 이름(줄바꿈 구분)에 추가 (이름 · 이미 있는 다른 이름은 건너뜀)
			{
				CString s = name;
				s.Trim();
				if (s.IsEmpty() || s.CompareNoCase(t.name) == 0)
					return;
				for (const CString& e : CVideoLibrary::SplitLines(t.subName))
					if (e.CompareNoCase(s) == 0)
						return;
				t.subName.Trim();
				t.subName += (t.subName.IsEmpty() ? CString() : CString(L"\n")) + s;
			};
			// 3) 병합: 영상 태그 바꿈 → 오른쪽 태그의 이름 · 다른 이름 · 영어 · 일본어 이름을 왼쪽 태그의 다른 이름으로 → 오른쪽 태그 삭제
			for (const auto& m : mergeList)
			{
				const int si = m_lib.FindNamed(LIST_TAG, m.first);
				int di = m_lib.FindNamed(LIST_TAG, m.second);
				if (di < 0 || si == di)
					continue;
				m_lib.RenameNamedInVideos(LIST_TAG, m.first, m.second);   // 모든 영상 (이미 왼쪽 태그가 있으면 하나로)
				if (si >= 0)
				{
					const NamedInfo s = m_lib.tagInfos[si];
					NamedInfo& d = m_lib.tagInfos[di];
					addSub(d, s.name);
					for (const CString& e : CVideoLibrary::SplitLines(s.subName))
						addSub(d, e);
					if (d.nameEn.IsEmpty()) d.nameEn = s.nameEn; else addSub(d, s.nameEn);
					if (d.nameJa.IsEmpty()) d.nameJa = s.nameJa; else addSub(d, s.nameJa);
					if (d.memo.IsEmpty()) d.memo = s.memo;
					if (d.image.IsEmpty()) d.image = s.image;
					if (s.favorite) d.favorite = true;
					m_lib.tagInfos.erase(m_lib.tagInfos.begin() + si);
				}
				else
					addSub(m_lib.tagInfos[di], m.first);   // 목록에 없던 태그: 이름만 다른 이름으로
				for (CString& o : out)   // 이 영상의 남길 태그도 왼쪽 태그로
					if (o.CompareNoCase(m.first) == 0)
						o = m.second;
				libChanged = true;
			}
			// 4) 다른 이름 추가: 웹 이름이 아직 어느 태그도 아니면 오른쪽 태그의 다른 이름으로 (태그 목록에 없는 태그면 등록)
			for (const auto& al : aliasList)
			{
				if (m_lib.FindNamed(LIST_TAG, al.second) >= 0)
					continue;   // 그사이 다른 태그 이름이 됨
				int n = m_lib.FindNamed(LIST_TAG, al.first);
				if (n < 0)
				{
					NamedInfo info;
					info.name = al.first;
					m_lib.tagInfos.push_back(info);
					n = static_cast<int>(m_lib.tagInfos.size()) - 1;
				}
				addSub(m_lib.tagInfos[n], al.second);
				libChanged = true;
			}
			// 남길 태그 중복 정리 (병합으로 같은 태그가 됐을 수 있음)
			{
				std::vector<CString> uniq;
				for (const CString& o : out)
					if (std::find_if(uniq.begin(), uniq.end(), [&](const CString& u) { return u.CompareNoCase(o) == 0; }) == uniq.end())
						uniq.push_back(o);
				out.swap(uniq);
			}
			if (libChanged)
			{
				// 다른 이름 · 병합은 연결 창 확인 때 바로 저장 (다음 확인 창을 취소해도 남음)
				if (!m_lib.Save())
					AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
				MarkCategoriesDirty();
				if (!mergeList.empty())
				{
					m_grid.Invalidate(FALSE);
					if (m_curItem >= 0)
						ShowDetails(m_curItem);   // 상세 칸의 태그도 병합된 이름으로 (나중에 저장할 때 예전 태그가 되살아나지 않게)
				}
			}
		}
		merged.tags = CVideoLibrary::JoinList(out);
	}

	// 2단계: 읽어낸 결과를 확인 / 수정한 뒤 적용
	CString confirmed, coverPick;
	if (pick)
	{
		// 플러그인 결과: 확인 창 대신 채울 항목 고르기 (체크한 항목만 바뀌고 나머지는 지금 값 그대로)
		const VideoItem& curItem = m_lib.items[idx];
		std::vector<PluginPickRow> rows;
		auto row = [&rows](LPCWSTR key, LPCWSTR label, const CString& cur, const CString& val, bool provided)
		{
			CString v = val, c = cur;
			v.Trim();
			c.Trim();
			if (v.IsEmpty() || (!provided && v == c))
				return;   // 플러그인이 주지 않은 항목
			PluginPickRow r;
			r.key = key;
			r.label = label;
			r.cur = c;
			r.value = v;
			r.same = (v == c);
			rows.push_back(r);
		};
		row(L"code",        L"품번",        curItem.code,        merged.code,        !fetched.code.IsEmpty());
		row(L"title",       L"제목",        curItem.title,       merged.title,       !fetched.title.IsEmpty());
		row(L"release",     L"발매일",      curItem.release,     merged.release,     !fetched.release.IsEmpty());
		row(L"actors",      L"배우",        curItem.actors,      merged.actors,      !fetched.actors.IsEmpty());
		row(L"studio",      L"제작사",      curItem.studio,      merged.studio,      !fetched.studio.IsEmpty());
		row(L"label",       L"레이블",      curItem.label,       merged.label,       !fetched.label.IsEmpty());
		row(L"series",      L"품번 시리즈", curItem.series,      merged.series,      !fetched.series.IsEmpty());
		row(L"seriesTitle", L"시리즈",      curItem.seriesTitle, merged.seriesTitle, !fetched.seriesTitle.IsEmpty());
		row(L"tags",        L"태그",        curItem.tags,        merged.tags,        !fetched.tags.IsEmpty());
		if (!pick->imagePath.IsEmpty())
		{
			// 맨 아래 이미지 줄: 가져온 커버 → 지금 커버 (썸네일 더블클릭 = 원본 보기)
			PluginPickRow r;
			r.key = L"cover";
			r.label = L"커버 이미지";
			r.cur = FindImageFor(curItem.path);
			r.value = pick->imagePath;
			r.image = true;
			rows.push_back(r);
		}
		bool anyDiff = false;
		for (const PluginPickRow& r : rows)
			if (!r.same) anyDiff = true;
		if (rows.empty() || (!anyDiff && pick->applyAll))
			return;   // 가져온 값이 없음 / 모두 지금 값과 같고 이미 선택을 정함 (첫 결과는 모두 같아도 창을 띄워 선택을 정하게)
		std::vector<PluginPickRow> chosen = rows;
		pick->ApplyDefaults(chosen);
		if (!pick->applyAll)
		{
			CPluginPickDlg pickDlg(L"채울 항목 고르기 - " + fileName,
				L"[" + pick->pluginName + L"] 이 가져온 값입니다. 채울 항목을 체크하세요 (가져온 값은 고칠 수 있음). 체크한 항목만 바뀌고 나머지는 지금 값 그대로입니다.",
				chosen, pick->remaining, this);
			pickDlg.DoModal();
			if (pickDlg.m_result == IDCANCEL)
			{
				pick->stop = true;   // 남은 결과도 모두 그만
				return;
			}
			if (pickDlg.m_result != IDOK)
				return;   // 이 영상만 건너뜀
			chosen = pickDlg.m_rows;
			for (const PluginPickRow& r : chosen)
				pick->states[r.key] = r.check;   // 다음에도 같은 항목 (플러그인별 기억, 같음 줄 포함)
			pick->SaveRemembered();
			pick->applyAll = pickDlg.m_applyAll;
		}
		VideoItem fin = curItem;
		bool any = false;
		for (const PluginPickRow& r : chosen)
		{
			if (!r.check)
				continue;   // 같음 줄도 체크했으면 적용 (고친 값이면 그 값으로)
			if (r.image)
			{
				coverPick = r.value;   // 아래에서 영상 폴더로 복사
				continue;
			}
			any = true;
			if (r.key == L"code")             fin.code = r.value;
			else if (r.key == L"title")       fin.title = r.value;
			else if (r.key == L"release")     fin.release = r.value;
			else if (r.key == L"actors")      { fin.actors = r.value; fin.actorAliases.Empty(); }   // 과거 이름은 "배우:" 로 정해짐
			else if (r.key == L"studio")      fin.studio = r.value;
			else if (r.key == L"label")       fin.label = r.value;
			else if (r.key == L"series")      fin.series = r.value;
			else if (r.key == L"seriesTitle") fin.seriesTitle = r.value;
			else if (r.key == L"tags")        fin.tags = r.value;
		}
		if (!any && coverPick.IsEmpty())
			return;
		if (any)
			confirmed = CVideoLibrary::VideoInfoText(fin);
	}
	else
	{
		CTextInfoDlg dlg2(L"읽어낸 정보 확인 - " + fileName,
			L"붙여넣은 내용에서 읽어낸 결과입니다. 확인하고 필요하면 고친 뒤 확인을 누르면 적용됩니다.",
			CVideoLibrary::VideoInfoText(merged), this);
		if (dlg2.DoModal() != IDOK)
			return;
		confirmed = dlg2.m_text;
	}
	if (!confirmed.IsEmpty())
		ApplyTextToVideo(idx, confirmed);   // 저장 포함
	if (!coverPick.IsEmpty() && idx < static_cast<int>(m_lib.items.size()))
	{
		// 가져온 커버: [이미지 검색] 저장과 같이 영상 파일 옆 "영상이름.확장자" (분할 영상은 순번을 뗀 이름, 예전 이미지는 휴지통)
		const CString vpath = m_lib.items[idx].path;
		if (ApplyVideoImage(CVideoLibrary::PartGroupPath(vpath), coverPick))
		{
			const std::vector<size_t> sibs = m_lib.PartSiblings(static_cast<size_t>(idx));
			if (!sibs.empty() || CVideoLibrary::PartGroupPath(vpath) != vpath)
			{
				std::vector<CString> paths;
				paths.push_back(vpath);
				for (size_t si : sibs)
					paths.push_back(m_lib.items[si].path);
				RecyclePartImages(paths, CVideoLibrary::PartGroupPath(vpath));
			}
			ResetThumbnails();
			if (m_curItem == idx)
				UpdatePreview(m_curItem);
		}
		else
			AfxMessageBox(L"가져온 이미지를 영상 폴더에 저장하지 못했습니다.\n\n" + vpath, MB_ICONWARNING);
	}
	if (pick)
		pick->applied = true;
}

void CRuliTissueDlg::ApplyTextToVideo(int idx, const CString& text)
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
		return;
	VideoItem v = m_lib.items[idx];
	CVideoLibrary::ClearVideoTextFields(v);
	m_lib.ApplyVideoText(v, text);
	VideoItem& dst = m_lib.items[idx];
	dst.code = v.code; dst.title = v.title; dst.release = v.release; dst.rating = v.rating; dst.oCount = v.oCount; dst.censor = v.censor;
	dst.actors = v.actors; dst.actorAliases = v.actorAliases; dst.studio = v.studio; dst.label = v.label; dst.series = v.series; dst.seriesTitle = v.seriesTitle; dst.tags = v.tags;
	dst.pending = false;   // 정보를 입력했으면 정식 DB 로
	m_lib.NormalizeVideoActors(dst);
	m_lib.SyncPartGroup(static_cast<size_t>(idx));   // 분할 파일도 같은 정보
	m_lib.SyncActorsFromVideos();   // 새 배우 / 스튜디오 / 태그는 목록에도 추가
	m_lib.SyncNamedFromVideos();
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);

	MarkCategoriesDirty();
	ApplyFilter();
	if (m_curItem == idx)
		ShowDetails(idx);
	UpdateStatus();
	m_list.Invalidate(FALSE);
	m_grid.Invalidate(FALSE);
}

void CRuliTissueDlg::OnActorTextInfo()
{
	if (!IsActorGridMode())
		return;
	const int idx = SelectedActorIndex();
	if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
		return;
	const ActorInfo& cur = m_lib.actors[idx];
	CTextInfoDlg dlg(L"텍스트로 정보 입력 - " + cur.name,
		L"배우 폴더 txt 와 같은 \"항목: 값\" 형식입니다 (스캔 때 읽는 규칙과 같음). 입력한 내용으로 바뀌고, 지운 항목은 비워집니다.\r\n"
		L"항목: 다른이름(# 구분) · 성별 · 생년월일 · 국적 · 키 · 치수 · 가슴/허리/엉덩이 · 컵 · 데뷔 · 은퇴 · URL(한 줄에 하나, 여러 줄)  (이름 · 별점 · 즐겨찾기 · 메모는 바뀌지 않음)",
		CVideoLibrary::ActorInfoText(cur), this);
	if (dlg.DoModal() != IDOK)
		return;

	ActorInfo a = m_lib.actors[idx];
	CVideoLibrary::ClearActorTextFields(a);
	CVideoLibrary::ApplyActorText(a, dlg.m_text);
	m_lib.actors[idx] = a;
	m_lib.CleanupActorAliases();        // 이름과 같은 별칭 정리
	m_lib.NormalizeAllVideoActors();    // 새 별칭으로 적힌 영상 배우 → 배우 이름 + 참여 별칭
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);

	ResetThumbnails();   // 기본 이미지(성별)가 바뀌었을 수 있음
	RebuildActorGrid();
	ShowActorInfo(SelectedActorIndex());
	MarkCategoriesDirty();
}

void CRuliTissueDlg::OnActorPasteInfo()
{
	// 배우 탭: 배우 프로필 사이트 화면을 복사한 글 → 읽어낸 항목만 덮어써서 확인 창 → 적용 (영상의 [웹페이지 내용 붙여넣기] 와 같은 흐름)
	if (!IsActorGridMode())
		return;
	const int idx = SelectedActorIndex();
	if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
		return;
	const CString name = m_lib.actors[idx].name;

	// 1단계: 사이트 화면 글 붙여넣기
	CTextInfoDlg dlg(L"웹페이지 내용 붙여넣기 - " + name,
		L"배우 프로필 사이트 화면을 드래그해 복사(Ctrl+C)한 뒤 여기에 붙여넣으세요(Ctrl+V).\r\n"
		L"생년월일 / 키 / 치수(B W H) / 컵 / 국적 / 데뷔 / 은퇴 / 다른 이름, 生年月日 / 身長 / スリーサイズ / カップ / 出身地 / デビュー / 別名 같은 항목을 찾아 읽습니다.",
		CString(), this);
	dlg.m_pasteButton = true;   // [공백라인 제거]
	if (dlg.DoModal() != IDOK)
		return;
	PasteActorInfoText(idx, CVideoLibrary::ParsePastedActorText(dlg.m_text));
}

void CRuliTissueDlg::PasteActorInfoText(int idx, const CString& info, PluginPickState* pick)
{
	// 배우 정보 "항목: 값" 글 → 읽어낸 항목만 덮어써서 확인 창 → 적용 ([웹페이지 내용 붙여넣기] · 플러그인 결과)
	if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
		return;
	const CString name = m_lib.actors[idx].name;
	// "이름: …" 줄 (붙여넣은 글 맨 앞의 ":" 없는 줄들 → "한글(English, 日本語)") - ApplyActorText 는 이름을 읽지 않으므로 따로
	auto nameLineOf = [](const CString& text) -> CString
	{
		CString t = text;
		t.Replace(L"\r\n", L"\n");
		int pos = 0;
		while (pos <= t.GetLength())
		{
			int nl = t.Find(L'\n', pos);
			if (nl < 0) nl = t.GetLength();
			CString l = t.Mid(pos, nl - pos);
			pos = nl + 1;
			l.Trim();
			const int sep = l.FindOneOf(L":\xFF1A");
			if (sep <= 0)
				continue;
			CString k = l.Left(sep);
			k.Trim();
			if (k == L"이름" || k.CompareNoCase(L"name") == 0)
			{
				CString v = l.Mid(sep + 1);
				v.Trim();
				CVideoLibrary::RemoveListCommas(v);   // 구분 쉼표는 이름에 쓸 수 없음 (괄호 안 쉼표는 허용)
				return v;
			}
		}
		return CString();
	};
	const CString pastedName = nameLineOf(info);
	ActorInfo fetched;
	fetched.name = pastedName.IsEmpty() ? name : pastedName;   // 다른 이름이 배우 이름과 같으면 빼기 위해
	const bool anyField = !info.IsEmpty() && CVideoLibrary::ApplyActorText(fetched, info);
	if (!anyField && pastedName.IsEmpty() && !(pick && !pick->imagePath.IsEmpty()))   // 플러그인이 사진만 준 경우는 계속
	{
		AfxMessageBox(L"붙여넣은 내용에서 배우 정보를 찾지 못했습니다.", MB_ICONINFORMATION);
		return;
	}

	// 읽어낸 항목만 기존 정보에 덮어쓰기 (없는 항목은 그대로, 다른 이름은 합침)
	ActorInfo merged = m_lib.actors[idx];
	if (!pastedName.IsEmpty())
		merged.name = pastedName;   // 확인 창의 "이름:" 줄 (고치면 그 이름으로)
	auto take = [](CString& dst, const CString& src) { if (!src.IsEmpty()) dst = src; };
	take(merged.gender, fetched.gender);
	take(merged.birth, fetched.birth);
	take(merged.nationality, fetched.nationality);
	take(merged.height, fetched.height);
	take(merged.bust, fetched.bust);
	take(merged.waist, fetched.waist);
	take(merged.hip, fetched.hip);
	take(merged.cup, fetched.cup);
	take(merged.debut, fetched.debut);
	take(merged.retire, fetched.retire);
	if (!fetched.aliases.IsEmpty())
	{
		// 다른 이름 (사이트에는 이름 변경 순서 = 오래된 것부터 → ApplyActorText 가 이미 역순으로 읽음: fetched.aliases = 최근 이름부터)
		//  - 배우 관리 창 이름 콤보에 그 순서대로 (현재 이름 다음에 가장 최근 과거 이름)
		//  - 현재 이름과 같은 이름(언어 단위로 같음)은 버림 (변경 내역의 마지막 = 현재 이름)
		//  - 이미 등록된 다른 이름과 같은 이름이면: 구성요소(언어 수)가 더 많은 쪽으로 대체 ("아오이" → "아오이(Aoi, 葵)")
		//  - 사이트에 없는 기존 다른 이름은 뒤에 그대로 남김
		std::vector<CString> existing = CVideoLibrary::SplitList(merged.aliases);
		std::vector<bool> used(existing.size(), false);
		std::vector<CString> result;
		auto sameName = [](const CString& a, const CString& b)
		{
			return a.CompareNoCase(b) == 0 || CVideoLibrary::SameNameByLang(a, b);
		};
		for (const CString& web : CVideoLibrary::SplitList(fetched.aliases))
		{
			if (sameName(web, merged.name))
				continue;   // 현재 이름
			bool dup = false;
			for (const CString& r : result)
				if (sameName(r, web)) { dup = true; break; }
			if (dup)
				continue;
			CString pick = web;
			for (size_t e = 0; e < existing.size(); ++e)
			{
				if (used[e] || !sameName(existing[e], web))
					continue;
				used[e] = true;
				if (CVideoLibrary::NameLangCount(existing[e]) >= CVideoLibrary::NameLangCount(web))
					pick = existing[e];   // 기존 이름이 같거나 더 완전하면 그대로
			}
			result.push_back(pick);
		}
		for (size_t e = 0; e < existing.size(); ++e)
		{
			if (used[e] || sameName(existing[e], merged.name))
				continue;
			bool dup = false;
			for (const CString& r : result)
				if (sameName(r, existing[e])) { dup = true; break; }
			if (!dup)
				result.push_back(existing[e]);
		}
		merged.aliases = CVideoLibrary::JoinList(result);
	}

	// 2단계: 확인 / 수정 후 적용 (텍스트로 정보 입력과 같은 형식 · 같은 적용)
	CString confirmed, photoPick;
	bool memoPicked = false;   // 플러그인 고르기 창에서 메모를 체크함 (ApplyActorText 는 비어 있을 때만 메모를 채우므로 따로)
	CString memoPick;
	if (pick)
	{
		// 플러그인 결과: 확인 창 대신 채울 항목 고르기
		const ActorInfo& cur = m_lib.actors[idx];
		std::vector<PluginPickRow> rows;
		auto row = [&rows](LPCWSTR key, LPCWSTR label, const CString& c0, const CString& v0, bool provided)
		{
			CString v = v0, c = c0;
			v.Trim();
			c.Trim();
			if (v.IsEmpty() || (!provided && v == c))
				return;
			PluginPickRow r;
			r.key = key;
			r.label = label;
			r.cur = c;
			r.value = v;
			r.same = (v == c);
			rows.push_back(r);
		};
		auto urlText = [](const CString& urls) { CString s; for (const CString& u : CVideoLibrary::SplitUrls(urls)) { if (!s.IsEmpty()) s += L" | "; s += u; } return s; };
		CString urlsMerged;
		{
			std::vector<CString> all = CVideoLibrary::SplitUrls(cur.urls);
			for (const CString& u : CVideoLibrary::SplitUrls(fetched.urls))
				all.push_back(u);
			urlsMerged = CVideoLibrary::JoinUrls(all);   // 지금 링크 + 가져온 링크 (중복 제거)
		}
		row(L"name",        L"이름",     cur.name,        merged.name,        !pastedName.IsEmpty());
		row(L"aliases",     L"다른 이름", cur.aliases,     merged.aliases,     !fetched.aliases.IsEmpty());
		row(L"gender",      L"성별",     cur.gender,      merged.gender,      !fetched.gender.IsEmpty());
		row(L"birth",       L"생년월일", cur.birth,       merged.birth,       !fetched.birth.IsEmpty());
		row(L"nationality", L"국적",     cur.nationality, merged.nationality, !fetched.nationality.IsEmpty());
		row(L"height",      L"키",       cur.height,      merged.height,      !fetched.height.IsEmpty());
		row(L"bust",        L"가슴",     cur.bust,        merged.bust,        !fetched.bust.IsEmpty());
		row(L"waist",       L"허리",     cur.waist,       merged.waist,       !fetched.waist.IsEmpty());
		row(L"hip",         L"엉덩이",   cur.hip,         merged.hip,         !fetched.hip.IsEmpty());
		row(L"cup",         L"컵",       cur.cup,         merged.cup,         !fetched.cup.IsEmpty());
		row(L"debut",       L"데뷔",     cur.debut,       merged.debut,       !fetched.debut.IsEmpty());
		row(L"retire",      L"은퇴",     cur.retire,      merged.retire,      !fetched.retire.IsEmpty());
		row(L"urls",        L"링크",     urlText(cur.urls), urlText(urlsMerged), !fetched.urls.IsEmpty());
		row(L"memo",        L"메모",     cur.memo,        fetched.memo,       !fetched.memo.IsEmpty());
		if (!pick->imagePath.IsEmpty())
		{
			// 맨 아래 이미지 줄: 가져온 사진 → 지금 사진 (썸네일 더블클릭 = 원본 보기)
			PluginPickRow r;
			r.key = L"photo";
			r.label = L"사진";
			r.cur = ::PathFileExistsW(cur.photo) ? cur.photo : CString();
			r.value = pick->imagePath;
			r.image = true;
			rows.push_back(r);
		}
		bool anyDiff = false;
		for (const PluginPickRow& r : rows)
			if (!r.same) anyDiff = true;
		if (rows.empty() || (!anyDiff && pick->applyAll))
			return;
		std::vector<PluginPickRow> chosen = rows;
		pick->ApplyDefaults(chosen);
		if (!pick->applyAll)
		{
			CPluginPickDlg pickDlg(L"채울 항목 고르기 - " + name,
				L"[" + pick->pluginName + L"] 이 가져온 값입니다. 채울 항목을 체크하세요 (가져온 값은 고칠 수 있음). 체크한 항목만 바뀌고 나머지는 지금 값 그대로입니다. (이름을 바꾸면 영상의 배우 이름도 바뀜)",
				chosen, pick->remaining, this);
			pickDlg.DoModal();
			if (pickDlg.m_result == IDCANCEL)
			{
				pick->stop = true;
				return;
			}
			if (pickDlg.m_result != IDOK)
				return;
			chosen = pickDlg.m_rows;
			for (const PluginPickRow& r : chosen)
				pick->states[r.key] = r.check;   // 같음 줄 포함
			pick->SaveRemembered();
			pick->applyAll = pickDlg.m_applyAll;
		}
		ActorInfo fin = cur;
		bool any = false;
		for (const PluginPickRow& r : chosen)
		{
			if (!r.check)
				continue;   // 같음 줄도 체크했으면 적용 (고친 값이면 그 값으로)
			any = true;
			if (r.image)                      photoPick = r.value;   // 아래에서 DB 폴더(images\actors)로 복사
			else if (r.key == L"name")        fin.name = r.value;
			else if (r.key == L"aliases")     fin.aliases = CVideoLibrary::JoinList(CVideoLibrary::SplitList(r.value));
			else if (r.key == L"gender")      fin.gender = r.value;
			else if (r.key == L"birth")       fin.birth = r.value;
			else if (r.key == L"nationality") fin.nationality = r.value;
			else if (r.key == L"height")      fin.height = r.value;
			else if (r.key == L"bust")        fin.bust = r.value;
			else if (r.key == L"waist")       fin.waist = r.value;
			else if (r.key == L"hip")         fin.hip = r.value;
			else if (r.key == L"cup")         fin.cup = r.value;
			else if (r.key == L"debut")       fin.debut = r.value;
			else if (r.key == L"retire")      fin.retire = r.value;
			else if (r.key == L"memo")        { memoPicked = true; memoPick = r.value; }
			else if (r.key == L"urls")        fin.urls = CVideoLibrary::JoinUrls(CVideoLibrary::SplitUrls(r.value));
		}
		if (!any)
			return;
		confirmed = CVideoLibrary::ActorInfoText(fin);
	}
	else
	{
		CTextInfoDlg dlg2(L"읽어낸 정보 확인 - " + name,
			L"붙여넣은 내용에서 읽어낸 결과입니다. 확인하고 필요하면 고친 뒤 확인을 누르면 적용됩니다. (\"이름:\" 을 바꾸면 배우 이름도 바뀜, 별점 · 즐겨찾기 · 메모는 그대로)",
			CVideoLibrary::ActorInfoText(merged), this);
		if (dlg2.DoModal() != IDOK)
			return;
		confirmed = dlg2.m_text;
	}
	if (pick)
		pick->applied = true;
	ActorInfo a = m_lib.actors[idx];
	CVideoLibrary::ClearActorTextFields(a);
	CVideoLibrary::ApplyActorText(a, confirmed);
	if (memoPicked)
		a.memo = memoPick;   // 기존 메모를 가져온 메모로 바꿈
	if (!photoPick.IsEmpty())
	{
		// 가져온 사진: [사진 검색] 과 같이 DB 폴더(images\actors)에 복사해서 등록
		const CString copy = CVideoLibrary::StoreImageCopy(photoPick, L"actors");
		if (!copy.IsEmpty())
			a.photo = copy;
		else
			AfxMessageBox(L"가져온 사진을 DB 폴더로 복사하지 못했습니다.", MB_ICONWARNING);
	}
	// 이름이 바뀌었으면 배우 이름 변경 (영상의 배우 이름도, 예전 이름이 언어 단위로도 다르면 다른 이름으로 남김)
	{
		const CString newName = nameLineOf(confirmed);
		if (!newName.IsEmpty() && newName != a.name)
		{
			const int other = m_lib.FindActor(newName);
			if (other >= 0 && other != idx)
				AfxMessageBox(L"같은 이름의 배우가 이미 있어 이름은 바꾸지 않았습니다.\n\n" + newName, MB_ICONWARNING);
			else
			{
				const CString oldName = a.name;
				m_lib.RenameActorInVideos(oldName, newName);
				a.name = newName;
				if (!CVideoLibrary::SameNameByLang(oldName, newName))
				{
					std::vector<CString> al = CVideoLibrary::SplitList(a.aliases);
					al.push_back(oldName);
					a.aliases = CVideoLibrary::JoinList(al);
				}
			}
		}
	}
	m_lib.actors[idx] = a;

	// 과거 이름(다른 이름)과 언어별 이름이 같은 다른 배우가 따로 등록되어 있으면 → 이 배우로 병합
	//  - 그 배우로 등록된 영상은 이 배우 + 참여 별칭 = 그 과거 이름 (마지막 이름이 아니라 그때 쓰던 이름으로)
	//  - 그 배우의 정보는 이 배우에 비어 있는 칸만 채우고, 다른 이름은 합친 뒤 그 배우 항목은 삭제
	bool mergedAny = false;
	{
		struct MergeItem { CString other; CString past; };
		std::vector<MergeItem> merges;
		for (const CString& past : CVideoLibrary::SplitList(a.aliases))
		{
			for (size_t j = 0; j < m_lib.actors.size(); ++j)
			{
				if (static_cast<int>(j) == idx)
					continue;
				const ActorInfo& o = m_lib.actors[j];
				bool similar = CVideoLibrary::SameNameByLang(o.name, past);
				for (const CString& oa : CVideoLibrary::SplitList(o.aliases))
					if (!similar && CVideoLibrary::SameNameByLang(oa, past)) similar = true;
				if (!similar)
					continue;
				bool dup = false;
				for (const MergeItem& m : merges)
					if (m.other.CompareNoCase(o.name) == 0) { dup = true; break; }
				if (!dup)
					merges.push_back({ o.name, past });
			}
		}
		if (!merges.empty())
		{
			CString msg;
			msg.Format(L"과거 이름과 같은 배우가 따로 등록되어 있습니다. '%s'(으)로 병합할까요?\n\n", static_cast<LPCWSTR>(a.name));
			for (const MergeItem& m : merges)
			{
				CString line;
				line.Format(L"  '%s' → 과거 이름 '%s'  (영상 %d개)\n", static_cast<LPCWSTR>(m.other), static_cast<LPCWSTR>(m.past), m_lib.CountVideosWithActor(m.other));
				msg += line;
			}
			msg += L"\n병합하면 그 배우의 영상은 이 배우(참여 별칭 = 과거 이름)로 바뀌고, 그 배우 정보는 비어 있는 칸만 가져온 뒤 삭제됩니다.";
			if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION) != IDYES)
				merges.clear();
		}
		for (const MergeItem& m : merges)
		{
			const int j = m_lib.FindActor(m.other);
			const int cur = m_lib.FindActor(a.name);
			if (j < 0 || cur < 0 || j == cur)
				continue;
			MergeActorInto(j, cur, m.past);
			mergedAny = true;
		}
	}
	m_lib.CleanupActorAliases();        // 이름과 같은 별칭 정리
	m_lib.NormalizeAllVideoActors();    // 새 별칭으로 적힌 영상 배우 → 배우 이름 + 참여 별칭
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);

	ResetThumbnails();   // 기본 이미지(성별)가 바뀌었을 수 있음
	RebuildActorGrid();
	ShowActorInfo(SelectedActorIndex());
	MarkCategoriesDirty();
	if (mergedAny)
		ApplyFilter();   // 병합으로 영상의 배우가 바뀜
}

void CRuliTissueDlg::OnBnClickedChangeImage()
{
	if (m_curItem < 0 || m_curItem >= static_cast<int>(m_lib.items.size()) || IsItemOffline(m_curItem))
		return;
	CFileDialog dlg(TRUE, nullptr, nullptr, OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
		L"이미지 파일 (*.jpg;*.jpeg;*.png;*.webp;*.bmp;*.gif;*.tif;*.tiff;*.svg)|*.jpg;*.jpeg;*.png;*.webp;*.bmp;*.gif;*.tif;*.tiff;*.svg|모든 파일 (*.*)|*.*||",
		this);
	if (dlg.DoModal() != IDOK)
		return;
	const CString path = dlg.GetPathName();
	if (!SetPendingVideoImage(path, L"새 이미지: " + CString(::PathFindFileNameW(path)) + L"  (저장하면 적용)"))
		AfxMessageBox(L"이미지 파일을 열 수 없습니다.", MB_ICONWARNING);
}

bool CRuliTissueDlg::SetPendingVideoImage(const CString& path, const CString& label)
{
	if (m_curItem < 0 || m_curItem >= static_cast<int>(m_lib.items.size()))
		return false;
	if (IsItemOffline(m_curItem))
		return true;   // 연결 안 된 이동식 디스크 영상: 이미지 변경 안 함 (메시지 없이 무시)
	CImage test;
	if (!LoadImageFile(test, path))
		return false;
	// 저장 전까지는 미리보기만 바꿈 → [저장] 하면 영상 파일 옆에 복사
	m_pendingImage = path;   // (미리보기는 SFW 모자이크)
	m_preview.Clear();
	m_preview.SetImageFile(path, true);
	m_staticImage.SetWindowText(label);
	OnDetailsChanged();
	return true;
}

void CRuliTissueDlg::OnDropFiles(HDROP hDropInfo)
{
	// 영상 상세(영상 탭 / 배우 출연작)의 이미지 영역에 놓은 첫 번째 파일 → 새 이미지 (저장하면 적용)
	CPoint pt;
	::DragQueryPoint(hDropInfo, &pt);   // 대화상자 클라이언트 좌표
	CString file;
	const UINT count = ::DragQueryFileW(hDropInfo, 0xFFFFFFFF, nullptr, 0);
	if (count > 0)
	{
		const UINT len = ::DragQueryFileW(hDropInfo, 0, nullptr, 0);
		::DragQueryFileW(hDropInfo, 0, file.GetBuffer(len + 1), len + 1);
		file.ReleaseBuffer();
	}
	::DragFinish(hDropInfo);

	// 텍스트 파일(.txt)을 영상 카드 · 목록 줄에 놓으면 → 그 영상에 [웹페이지 내용 붙여넣기] (파일 내용을 붙여넣은 글로)
	if (!file.IsEmpty() && DropTextOnVideo(file, pt))
		return;

	if (file.IsEmpty() || !ShowVideoDetail() || !m_preview.GetSafeHwnd() || !m_preview.IsWindowVisible())
		return;
	CRect pr;
	m_preview.GetWindowRect(&pr);
	ScreenToClient(&pr);
	if (!pr.PtInRect(pt))
		return;   // 이미지 영역 밖에 놓음
	if (m_curItem < 0 || m_curItem >= static_cast<int>(m_lib.items.size()))
	{
		AfxMessageBox(L"이미지를 지정할 영상을 먼저 선택하세요.", MB_ICONINFORMATION);
		return;
	}
	if (::GetFileAttributesW(file) & FILE_ATTRIBUTE_DIRECTORY)
		return;
	SetForegroundWindow();
	if (!SetPendingVideoImage(file, L"끌어다 놓은 새 이미지: " + CString(::PathFindFileNameW(file)) + L"  (저장하면 적용)"))
		AfxMessageBox(L"이미지 파일을 열 수 없습니다.", MB_ICONWARNING);
}

bool CRuliTissueDlg::DropTextOnVideo(const CString& file, CPoint ptDlg)
{
	CString ext = ::PathFindExtensionW(file);
	ext.MakeLower();
	if (ext != L".txt" || (::GetFileAttributesW(file) & FILE_ATTRIBUTE_DIRECTORY))
		return false;
	if (VideoViewSlot() < 0)
		return false;   // 영상 화면(영상 탭 · 배우 출연작 · 제작사 / 태그 / 컬렉션 영상)이 아님

	// 놓은 자리의 영상 (격자 카드 또는 [리스트] 줄)
	int row = -1;
	CPoint screen = ptDlg;
	ClientToScreen(&screen);
	if (m_grid.GetSafeHwnd() && m_grid.IsWindowVisible())
	{
		CRect gr;
		m_grid.GetWindowRect(&gr);
		if (gr.PtInRect(screen))
		{
			CPoint p = screen;
			m_grid.ScreenToClient(&p);
			const int g = m_grid.HitTest(p);
			if (g >= 0)
				row = GridRowOf(g);
		}
	}
	if (row < 0 && m_list.GetSafeHwnd() && m_list.IsWindowVisible())
	{
		CRect lr;
		m_list.GetWindowRect(&lr);
		if (lr.PtInRect(screen))
		{
			CPoint p = screen;
			m_list.ScreenToClient(&p);
			row = m_list.HitTest(p);
		}
	}
	if (row < 0 || row >= static_cast<int>(m_view.size()))
		return false;   // 카드 · 줄 밖 → 다른 처리 (이미지 영역 등)
	const int idx = m_view[row];
	if (IsItemOffline(idx))
	{
		AfxMessageBox(L"연결이 끊긴 영상에는 정보를 넣을 수 없습니다.", MB_ICONINFORMATION);
		return true;
	}

	// 파일 읽기: UTF-8 (BOM 있거나 없거나) · UTF-16 (BOM) · 그 외는 ANSI(시스템 코드 페이지)
	CString text;
	{
		CFile f;
		if (!f.Open(file, CFile::modeRead | CFile::shareDenyNone))
		{
			AfxMessageBox(L"텍스트 파일을 열 수 없습니다.", MB_ICONWARNING);
			return true;
		}
		const ULONGLONG size = f.GetLength();
		if (size > 4 * 1024 * 1024)
		{
			AfxMessageBox(L"텍스트 파일이 너무 큽니다. (4MB 까지)", MB_ICONWARNING);
			return true;
		}
		std::vector<char> buf(static_cast<size_t>(size) + 2, 0);
		const UINT got = f.Read(buf.data(), static_cast<UINT>(size));
		const unsigned char* b = reinterpret_cast<const unsigned char*>(buf.data());
		if (got >= 2 && b[0] == 0xFF && b[1] == 0xFE)
			text = CString(reinterpret_cast<const wchar_t*>(buf.data() + 2), static_cast<int>((got - 2) / 2));
		else if (got >= 2 && b[0] == 0xFE && b[1] == 0xFF)
		{
			std::vector<wchar_t> w((got - 2) / 2 + 1, 0);
			for (UINT i = 0; i + 1 < got - 2; i += 2)
				w[i / 2] = static_cast<wchar_t>((b[2 + i] << 8) | b[3 + i]);
			text = CString(w.data(), static_cast<int>((got - 2) / 2));
		}
		else
		{
			int skip = (got >= 3 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF) ? 3 : 0;
			const int n = static_cast<int>(got) - skip;
			// UTF-8 로 엄격하게 풀어보고, 잘못된 바이트가 있으면 ANSI
			int wl = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, buf.data() + skip, n, nullptr, 0);
			const UINT cp = (wl > 0 || n == 0) ? CP_UTF8 : CP_ACP;
			if (cp == CP_ACP)
				wl = ::MultiByteToWideChar(CP_ACP, 0, buf.data() + skip, n, nullptr, 0);
			if (wl > 0)
			{
				::MultiByteToWideChar(cp, 0, buf.data() + skip, n, text.GetBuffer(wl), wl);
				text.ReleaseBuffer(wl);
			}
		}
	}
	text.Trim();
	if (text.IsEmpty())
	{
		AfxMessageBox(L"텍스트 파일이 비어 있습니다.", MB_ICONINFORMATION);
		return true;
	}

	SetForegroundWindow();
	CommitDetails();          // 편집 중인 내용 먼저 저장
	SelectViewRow(row);       // 놓은 영상을 골라 상세에 표시
	PasteVideoInfoText(idx, text);
	return true;
}

void CRuliTissueDlg::OnBnClickedSearchImage()
{
	if (m_curItem < 0 || m_curItem >= static_cast<int>(m_lib.items.size()) || IsItemOffline(m_curItem))
		return;
	// 검색어: 제목 칸 (비었으면 파일 이름), [2024.01.01] 같은 대괄호 부분은 뺌
	// 검색어: 품번이 있으면 품번, 없으면 제목 칸 (비었으면 파일 이름)
	CString query;
	m_editCode.GetWindowText(query);
	query.Trim();
	if (query.IsEmpty())
	{
		m_editTitle.GetWindowText(query);
		query.Trim();
	}
	if (query.IsEmpty())
	{
		query = m_lib.items[m_curItem].FileName();
		::PathRemoveExtensionW(query.GetBuffer());
		query.ReleaseBuffer();
	}
	for (;;)
	{
		const int a = query.Find(L'[');
		const int z = (a >= 0) ? query.Find(L']', a) : -1;
		if (a < 0 || z < 0)
			break;
		query.Delete(a, z - a + 1);
	}
	query.Replace(L'_', L' ');
	query.Trim();

	CImageSearchDlg dlg(query, this);
	if (dlg.DoModal() != IDOK || dlg.m_resultPath.IsEmpty())
		return;
	// 저장 전까지는 미리보기만 바꿈 → [저장] 하면 영상 파일 옆에 "영상이름.확장자" 로 복사
	m_pendingImage = dlg.m_resultPath;
	m_preview.Clear();
	m_preview.SetImageFile(m_pendingImage, true);
	m_staticImage.SetWindowText(L"검색한 새 이미지  (저장하면 적용)");
	OnDetailsChanged();
}

void CRuliTissueDlg::RecyclePartImages(const std::vector<CString>& videoPaths, const CString& keepBase)
{
	// 분할 파일마다 같은 이름의 이미지(ABC-123_2.jpg / ABC-123_2.mp4.jpg)를 휴지통으로 (대표 이름 이미지는 유지)
	static const wchar_t* const kImageExts[] = { L".jpg", L".jpeg", L".png", L".webp", L".bmp", L".gif", L".tif", L".tiff", L".svg" };
	CString keepStem = keepBase;
	const int kext = static_cast<int>(::PathFindExtensionW(keepBase) - static_cast<LPCWSTR>(keepBase));
	if (kext > 0)
		keepStem = keepBase.Left(kext);
	std::vector<wchar_t> from;
	for (const CString& vp : videoPaths)
	{
		CString stem = vp;
		const int extPos = static_cast<int>(::PathFindExtensionW(vp) - static_cast<LPCWSTR>(vp));
		if (extPos > 0)
			stem = vp.Left(extPos);
		if (stem.CompareNoCase(keepStem) == 0)
			continue;   // 대표 이름 그 자체 (ABC-123.mp4) → 방금 저장한 이미지
		for (const wchar_t* e : kImageExts)
		{
			const CString c1 = stem + e, c2 = vp + e;
			for (const CString& c : { c1, c2 })
			{
				if (::PathFileExistsW(c))
				{
					from.insert(from.end(), static_cast<LPCWSTR>(c), static_cast<LPCWSTR>(c) + c.GetLength());
					from.push_back(L'\0');
				}
			}
		}
	}
	if (from.empty())
		return;
	from.push_back(L'\0');   // 이중 NULL 종료
	SHFILEOPSTRUCTW op = {};
	op.hwnd = m_hWnd;
	op.wFunc = FO_DELETE;
	op.pFrom = from.data();
	op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
	::SHFileOperationW(&op);
}

bool CRuliTissueDlg::ApplyVideoImage(const CString& videoPath, const CString& src)
{
	if (videoPath.IsEmpty() || !::PathFileExistsW(src))
		return false;

	// 대상: 영상 파일과 같은 이름 + 원본 이미지 확장자   예: D:\영상\movie.mp4 + a.png → D:\영상\movie.png
	CString stem = videoPath;
	const int extPos = static_cast<int>(::PathFindExtensionW(videoPath) - static_cast<LPCWSTR>(videoPath));
	if (extPos > 0 && extPos < videoPath.GetLength())
		stem = videoPath.Left(extPos);
	CString ext = ::PathFindExtensionW(src);
	ext.MakeLower();
	if (ext.IsEmpty() || ext.GetLength() > 5)
		ext = L".jpg";
	const CString dst = stem + ext;
	if (dst.CompareNoCase(src) == 0)
		return true;   // 이미 그 파일

	// 원본 이미지를 먼저 임시로 복사 (원본이 지울 대상 안에 있어도 안전하게)
	const CString tmp = stem + L".vmtmp" + ext;
	if (!::CopyFileW(src, tmp, FALSE))
		return false;

	// 기존 이미지(다른 확장자 포함, movie.jpg / movie.mp4.jpg 등)는 휴지통으로 → 새 이미지가 표시되도록
	static const wchar_t* const kImageExts[] = { L".jpg", L".jpeg", L".png", L".webp", L".bmp", L".gif", L".tif", L".tiff", L".svg" };
	std::vector<wchar_t> from;
	for (const wchar_t* e : kImageExts)
	{
		const CString c1 = stem + e, c2 = videoPath + e;
		for (const CString& c : { c1, c2 })
		{
			if (::PathFileExistsW(c))
			{
				from.insert(from.end(), static_cast<LPCWSTR>(c), static_cast<LPCWSTR>(c) + c.GetLength());
				from.push_back(L'\0');
			}
		}
	}
	if (!from.empty())
	{
		from.push_back(L'\0');   // 이중 NULL 종료
		SHFILEOPSTRUCTW op = {};
		op.hwnd = m_hWnd;
		op.wFunc = FO_DELETE;
		op.pFrom = from.data();
		op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
		::SHFileOperationW(&op);
	}

	m_preview.Clear();   // 미리보기가 파일을 쥐고 있지 않도록 (메모리로 읽으므로 보통은 필요 없음)
	const bool ok = ::MoveFileExW(tmp, dst, MOVEFILE_REPLACE_EXISTING) != FALSE;
	if (!ok)
		::DeleteFileW(tmp);
	else
		::SetFileAttributesW(dst, FILE_ATTRIBUTE_NORMAL);
	return ok;
}

CString CRuliTissueDlg::FindImageFor(const CString& videoPath)
{
	static const wchar_t* const kImageExts[] = {
		L".jpg", L".jpeg", L".png", L".webp", L".bmp", L".gif", L".tif", L".tiff", L".svg"
	};

	// 1) 확장자를 뺀 같은 이름   예: movie.mp4 → movie.jpg
	CString stem = videoPath;
	const int ext = static_cast<int>(::PathFindExtensionW(videoPath) - static_cast<LPCWSTR>(videoPath));
	if (ext > 0 && ext < videoPath.GetLength())
		stem = videoPath.Left(ext);
	for (const wchar_t* e : kImageExts)
	{
		const CString candidate = stem + e;
		if (::PathFileExistsW(candidate))
			return candidate;
	}

	// 2) 확장자까지 포함한 이름 예: movie.mp4 → movie.mp4.jpg
	for (const wchar_t* e : kImageExts)
	{
		const CString candidate = videoPath + e;
		if (::PathFileExistsW(candidate))
			return candidate;
	}

	// 3) '_' 왼쪽만 같은 이름   예: ABC-123.mp4 ↔ ABC-123_cover.jpg, ABC-123_1080p.mp4 ↔ ABC-123.jpg
	//    (같은 폴더, 대소문자 무시, 여러 개면 이름 순으로 첫 번째)
	auto keyOf = [](const CString& stemName) -> CString
	{
		const int us = stemName.Find(L'_');
		CString k = (us >= 0) ? stemName.Left(us) : stemName;
		k.Trim();
		return k;
	};
	const CString dir = videoPath.Left(static_cast<int>(::PathFindFileNameW(videoPath) - static_cast<LPCWSTR>(videoPath)));
	const CString key = keyOf(stem.Mid(dir.GetLength()));
	if (key.IsEmpty())
		return CString();

	CString best, bestV;
	WIN32_FIND_DATAW fd = {};
	HANDLE h = ::FindFirstFileW(dir + key + L"*", &fd);   // 이름이 key 로 시작하는 파일만
	if (h != INVALID_HANDLE_VALUE)
	{
		do
		{
			if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
				continue;
			const CString name = fd.cFileName;
			const LPCWSTR fext = ::PathFindExtensionW(name);
			bool isImage = false;
			for (const wchar_t* e : kImageExts)
			{
				if (_wcsicmp(fext, e) == 0) { isImage = true; break; }
			}
			if (!isImage)
				continue;
			const CString imgStem = name.Left(static_cast<int>(fext - static_cast<LPCWSTR>(name)));
			if (keyOf(imgStem).CompareNoCase(key) != 0)
				continue;   // ABC-1234.jpg 처럼 앞부분만 같은 다른 작품은 제외
			if (imgStem.GetLength() > 2 && imgStem.Right(2).CompareNoCase(L"_V") == 0)
			{
				// 세로 커버(ABC-123_V.jpg)는 가로 커버가 하나도 없을 때만
				if (bestV.IsEmpty() || ::StrCmpLogicalW(name, bestV) < 0)
					bestV = name;
				continue;
			}
			if (best.IsEmpty() || ::StrCmpLogicalW(name, best) < 0)
				best = name;
		} while (::FindNextFileW(h, &fd));
		::FindClose(h);
	}
	if (best.IsEmpty())
		best = bestV;
	return best.IsEmpty() ? CString() : dir + best;
}

CString CRuliTissueDlg::FindVerticalImageFor(const CString& videoPath)
{
	// 세로 커버: 확장자를 뺀 파일 이름 + "_V" (예: ABC-123.mp4 → ABC-123_V.jpg)
	//  분할 영상(ABC-123_2.mp4)은 파트 번호를 뺀 이름 + "_V" (ABC-123_V.jpg - "_2_V" 는 찾지 않음, 모든 파트 공용)
	//  없으면 '_' 왼쪽 이름 + "_V" (ABC-123_1080p.mp4 → ABC-123_V.jpg)
	static const wchar_t* const kImageExts[] = {
		L".jpg", L".jpeg", L".png", L".webp", L".bmp", L".gif", L".tif", L".tiff", L".svg"
	};
	CString stem = videoPath;
	const int ext = static_cast<int>(::PathFindExtensionW(videoPath) - static_cast<LPCWSTR>(videoPath));
	if (ext > 0 && ext < videoPath.GetLength())
		stem = videoPath.Left(ext);
	const CString dir = videoPath.Left(static_cast<int>(::PathFindFileNameW(videoPath) - static_cast<LPCWSTR>(videoPath)));
	CString name = stem.Mid(dir.GetLength());
	CString partKey;
	int partNum = 0;
	if (SplitPartName(videoPath, partKey, partNum))
	{
		// 분할 파트: 마지막 "_번호" 를 뺀 이름
		const int last = name.ReverseFind(L'_');
		if (last > 0)
		{
			name = name.Left(last);
			stem = dir + name;
		}
	}
	std::vector<CString> bases = { stem };
	const int us = name.Find(L'_');
	if (us > 0)
	{
		CString key = name.Left(us);
		key.Trim();
		if (!key.IsEmpty())
			bases.push_back(dir + key);
	}
	for (const CString& b : bases)
		for (const wchar_t* e : kImageExts)
		{
			const CString candidate = b + L"_V" + e;
			if (::PathFileExistsW(candidate))
				return candidate;
		}
	return CString();
}

void CRuliTissueDlg::OpenImageViewer()
{
	// 상세 이미지 영역 더블클릭: 지금 보이는 이미지를 원본 크기로 팝업 창에
	//  - 영상 상세(영상 탭 / 배우 출연작 / 제작사 영상): 영상 이미지 (저장 전 새 이미지 · 커버 캐시 포함)
	//  - 배우 탭 상세: 배우 사진 (사진이 없어 기본 실루엣이면 열지 않음)
	CString caption;
	if (ShowVideoDetail())
	{
		if (m_curItem < 0 || m_curItem >= static_cast<int>(m_lib.items.size()))
			return;
		const VideoItem& v = m_lib.items[m_curItem];
		caption = v.code.IsEmpty() ? v.FileName() : v.code;
	}
	else if (m_mode == MODE_ACTOR)
	{
		if (m_actorSel < 0 || m_actorSel >= static_cast<int>(m_actorRows.size()))
			return;
		caption = m_lib.actors[m_actorRows[m_actorSel]].name;
	}
	else
		return;
	OpenImageViewerFile(m_preview.GetImageFile(), caption);
}

void CRuliTissueDlg::OpenImageViewerFile(const CString& path, const CString& caption)
{
	if (path.IsEmpty())
		return;   // 이미지 없음 (안내 문구 · 기본 이미지)
	if (!m_imageViewer.Open(this, path, true, caption))   // SFW 옵션이 켜져 있으면 모자이크
		AfxMessageBox(L"이미지 파일을 열 수 없습니다.", MB_ICONWARNING);
}

void CRuliTissueDlg::OnVideoCoverPick()
{
	// 커버 만들기: 슬라이더로 장면을 골라 커버(영상 옆 "영상이름.jpg", 분할 영상은 묶음 공용) · 스크린샷(<품번>_Screenshot\<영상 이름>_M01.jpg …)으로 저장
	const int idx = GetSelectedItem();
	if (idx < 0 || IsItemOffline(idx))
		return;
	const CString path = m_lib.items[idx].path;
	if (!::PathFileExistsW(path))
	{
		AfxMessageBox(L"영상 파일이 없습니다.", MB_ICONWARNING);
		return;
	}
	CommitDetails();
	CCoverPickDlg dlg(path, this);
	CString dir = path;
	::PathRemoveFileSpecW(dir.GetBuffer());
	dir.ReleaseBuffer();
	dlg.m_shotDir = dir + L"\\" + ShotFolderName(m_lib.items[idx].code) + L"\\";
	dlg.m_onSaveCover = [this, idx, path](const CString& jpg) -> bool
	{
		const CString group = CVideoLibrary::PartGroupPath(path);   // 분할 영상: 순번을 뗀 이름 (묶음 공용 커버)
		const CString cur = FindImageFor(path);
		if (!cur.IsEmpty() && AfxMessageBox(L"지금 커버를 이 장면으로 바꿀까요?\n\n지금 커버: " + CString(::PathFindFileNameW(cur)) +
			L"\n(같은 이름의 예전 이미지는 휴지통으로)", MB_YESNO | MB_ICONQUESTION) != IDYES)
			return false;
		if (!ApplyVideoImage(group, jpg))
		{
			AfxMessageBox(L"커버를 영상 폴더에 저장하지 못했습니다.", MB_ICONWARNING);
			return false;
		}
		const std::vector<size_t> sibs = m_lib.PartSiblings(static_cast<size_t>(idx));
		std::vector<CString> paths{ path };
		for (size_t si : sibs)
			paths.push_back(m_lib.items[si].path);
		if (!sibs.empty() || group != path)
			RecyclePartImages(paths, group);   // 파트별 이미지(ABC-123_2.jpg 등)가 있으면 그쪽이 먼저 보이므로 휴지통으로
		// 이동식 디스크: 커버 캐시도 새 이미지로 (캐시는 없을 때만 만들어지므로 직접 덮어씀)
		for (const CString& p : paths)
		{
			const CString cache = m_lib.CoverCacheFile(p);
			const CString img = FindImageFor(p);
			if (!cache.IsEmpty() && !img.IsEmpty())
				CVideoLibrary::SaveCoverCache(img, cache);
		}
		ResetThumbnails();   // 카드 · 목록 이미지 다시 읽기
		if (m_curItem >= 0)
			UpdatePreview(m_curItem);
		return true;
	};
	dlg.m_onShotSaved = [this]() { RefreshShotStrip(); };
	dlg.DoModal();
}

void CRuliTissueDlg::OnVideoScreenshot()
{
	const int idx = GetSelectedItem();
	if (idx < 0 || IsItemOffline(idx))
		return;
	const CString path = m_lib.items[idx].path;
	if (!::PathFileExistsW(path))
	{
		AfxMessageBox(L"영상 파일이 없습니다.", MB_ICONWARNING);
		return;
	}
	if ((m_shotBusy && path.CompareNoCase(m_shotVideoPath) == 0) || ShotQueuePos(path) > 0)
	{
		AfxMessageBox(L"이 영상은 이미 스크린샷을 추출하는 중이거나 대기열에 있습니다.", MB_ICONINFORMATION);
		return;
	}
	CString def;
	def.Format(L"%d", AfxGetApp()->GetProfileInt(L"Settings", L"ShotCount", 8));
	CInputDlg dlg(def, this, L"스크린샷 추출", L"찍을 장수 (1 ~ 100)");
	if (dlg.DoModal() != IDOK)
		return;
	const int count = _wtoi(dlg.m_value);
	if (count < 1 || count > 100)
	{
		AfxMessageBox(L"1 ~ 100 사이의 숫자를 입력하세요.", MB_ICONWARNING);
		return;
	}
	AfxGetApp()->WriteProfileInt(L"Settings", L"ShotCount", count);
	// 대기열 맨 뒤에 넣음 → 쉬고 있으면 바로 시작
	m_shotQueue.push_back({ path, count, ShotFolderName(m_lib.items[idx].code) });
	if (!m_shotBusy)
	{
		GetWindowText(m_shotTitleBase);   // 처음 시작할 때의 창 제목 (모두 끝나면 되돌림)
		StartNextShot();
	}
	else
	{
		UpdateShotTitle();
		InvalidateShotCards();   // 카드에 "(대기 n)"
	}
}

void CRuliTissueDlg::OnBnClickedExportTxt()
{
	if (AfxMessageBox(L"배우 · 영상 정보를 txt 파일로 만들까요?\n\n"
		L"· 영상: 저장된 영상마다 같은 폴더에 '영상 이름.txt' (예: ABC-123.mp4 → ABC-123.txt)\n"
		L"· 배우: 배우 폴더가 있는 배우마다 배우 폴더에 '배우 폴더 이름.txt'\n\n"
		L"같은 이름의 txt 가 있으면 덮어씁니다. (내용이 같으면 그대로 둠)",
		MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
		return;
	CommitDetails();   // 편집 중인 내용도 포함

	int vSame = 0, vFail = 0, aSame = 0, aNoFolder = 0, aFail = 0;
	int vWritten = 0, aWritten = 0;
	{
		CWaitCursor wait;
		vWritten = m_lib.ExportVideoInfoTxt(vSame, vFail);
		aWritten = m_lib.ExportActorInfoTxt(aSame, aNoFolder, aFail);
	}
	CString vFailText, aFailText;
	if (vFail) vFailText.Format(L", 실패 %d개", vFail);
	if (aFail) aFailText.Format(L", 실패 %d개", aFail);
	CString msg;
	msg.Format(L"정보 txt 생성 완료\n\n영상: %d개 생성/갱신, %d개 변경 없음%s\n배우: %d개 생성/갱신, %d개 변경 없음, 배우 폴더 없음 %d명%s",
		vWritten, vSame, static_cast<LPCWSTR>(vFailText), aWritten, aSame, aNoFolder, static_cast<LPCWSTR>(aFailText));
	AfxMessageBox(msg, (vFail || aFail) ? MB_ICONWARNING : MB_ICONINFORMATION);
}
