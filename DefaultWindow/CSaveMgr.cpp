#include "pch.h"
#include "CSaveMgr.h"
#include "CStageManager.h"
#include "CObj.h"
#include "CCharacter.h"
#include "CInventoryMgr.h"

// 싱글톤 인스턴스 초기화
CSaveMgr* CSaveMgr::m_pInstance = nullptr;


CSaveMgr::CSaveMgr()
	:m_CurIdx(0)
{
	//세이브 슬롯 이름 초기화
	for (int i = 0; i < 3; ++i)
		m_pFileNames[i] = L"";

}

CSaveMgr::~CSaveMgr()
{
}

void CSaveMgr::Initialize()
{
	// 세이브 슬롯은 총 3개로, 미리 확보한다.
	m_pSaveDatas.reserve(3);
	
	// 각 슬롯에 빈 세이브 데이터를 하나씩 생성해둔다.
	for (int i = 0; i < 3; ++i)
		m_pSaveDatas.push_back(SAVEDATA());

}


void CSaveMgr::Save_Data()
{
	// 현재 선택된 슬롯 번호에 해당하는 파일 경로를 만든 뒤,
	// 해당 파일을 쓰기 모드로 연다.
	HANDLE hFile = CreateFile(Make_SavePath(m_CurIdx+1), GENERIC_WRITE, NULL, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (INVALID_HANDLE_VALUE == hFile) return;
	
	DWORD	dwByte(0);

	// 현재 게임 상태와 이벤트 진행 상테를 세이브 데이터로 만든다.
	SAVEDATA	pData		=	Make_SaveData();
	EVENTDATA	pEventData  =	Make_EventData();

	// 기본 세이브 데이터와 이벤트 진행 데이터를 저장한다.
	Write_SaveData(hFile, pData,dwByte);
	Write_EventData(hFile, pEventData, dwByte);
	
	
	// 인벤토리 진행 데이터를 저장한다.
	CInventoryMgr::Get_Instance()->Save(hFile, pData);
	CloseHandle(hFile);

}

void CSaveMgr::Load_FileName(int iIdx)
{
	// 특정 세이브 슬롯 파일을 읽기 모드로 연다.
	// 이 함수는 전체 데이터를 불러오는 것이 아니라,
	// 슬롯에 표시할 저장 시간 문자열만 읽어오는 용도이다.
	HANDLE hFile = CreateFile(Make_SavePath(iIdx+1), GENERIC_READ, NULL, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (INVALID_HANDLE_VALUE == hFile) return;

	SAVEDATA		pData{};
	DWORD			dwByte(0);
	DWORD			dwLen = 0;

	// 먼저 저장 시간 문자열의 길이를 읽어온다.
	BOOL b = ReadFile(hFile, &dwLen, sizeof(DWORD), &dwByte, nullptr);
	// 읽어온 문자열 길이만큼 wstring 공간을 확보한다.
	pData.m_CurTime.resize(dwLen); 

	// 실제 저장 시간 문자열을 읽어온 뒤, 이를 슬롯 이름으로 지정한다.
	b=ReadFile(hFile, &pData.m_CurTime[0], sizeof(wchar_t) * dwLen, &dwByte, nullptr);
	m_pFileNames[iIdx] = pData.m_CurTime;
	CloseHandle(hFile);
	
}

void CSaveMgr::Load_Data()
{
	// 현재 선택된 세이브 슬롯 파일을 읽기 모드로 연다.
	HANDLE hFile = CreateFile(Make_SavePath(m_CurIdx+1), GENERIC_READ, NULL, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (INVALID_HANDLE_VALUE == hFile) return;

	DWORD			dwByte(0);
	SAVEDATA		pData{};
	EVENTDATA		pEventData{};
	DWORD			dwLen=0;

	// 저장 시간 문자열 길이를 읽어온다.
	BOOL b=ReadFile(hFile, &dwLen, sizeof(DWORD), &dwByte, nullptr);
	pData.m_CurTime.resize(dwLen);

	// 기본 세이브 데이터 읽기
	// 저장 시간, 저장 한 씬, HP, 코인 수를 읽어온다.
	Read_SaveData(hFile, pData, dwByte);

	// 이벤트 데이터 읽기
	Read_EventData(hFile, pEventData, dwByte);

	// 인벤토리 데이터 읽기
	CInventoryMgr::Get_Instance()->Load(hFile, pData);
	CInventoryMgr::Get_Instance()->Set_CoinCount(pData.m_iCoins);

	// 현재 슬롯의 세이브 데이터를 갱신한다.
	//저장되어 있던 이벤트 진행 상태를 실제 스테이지 매니저에 적용한다.
	m_pSaveDatas[m_CurIdx] = pData;
	Apply_Event(pEventData);


	CloseHandle(hFile);
}

wstring CSaveMgr::GetCurrentTimeWstring()
{
	time_t now = time(nullptr);
	tm localTime;
	localtime_s(&localTime, &now);

	std::wstringstream wss;
	wss << std::put_time(&localTime, L"%Y-%m-%d %H:%M:%S");
	return wss.str();
}

SAVEDATA CSaveMgr::Make_SaveData()
{
	SAVEDATA Data;

	// 저장 시각 / 현재 씬 번호 저장
	Data.m_CurTime =	GetCurrentTimeWstring();
	Data.m_CurScene =	CStageManager::Get_Instance()->GetCurSceneID();

	// 현재 플레이어 객체를 CCharacter 타입으로 얻어온다.
	// 캐릭터의 체력과 보유한 코인을 저장한다.
	CCharacter* pCharacter = dynamic_cast<CCharacter*>(CStageManager::Get_Instance()->GetPlayer());
	CheckNullResult(pCharacter, SAVEDATA());
	Data.m_iHp = pCharacter->Get_Hp();
	Data.m_iCoins = CInventoryMgr::Get_Instance()->Get_CoinCount();

	return Data;
}

EVENTDATA CSaveMgr::Make_EventData()
{
	EVENTDATA EventData;
	EventData.m_bGetFlower		=	CStageManager::Get_Instance()->Get_GetFlower();
	EventData.m_bKillMonsters	=	CStageManager::Get_Instance()->Get_KillAllMonsters();
	EventData.m_bOpen4Stage		=	CStageManager::Get_Instance()->Get_m_bOpen4Stage();

	return EventData;
}

void CSaveMgr::Write_SaveData(HANDLE hFile, const SAVEDATA& data,DWORD& dwByte)
{
	// wstring은 길이가 가변적이므로 문자열 자체를 저장하기 전에
	// 문자열 길이를 먼저 저장해야 한다.
	DWORD dwLen = data.m_CurTime.length();

	//기본 세이브 데이터
	WriteFile(hFile, &(dwLen), sizeof(DWORD), &dwByte, nullptr);
	WriteFile(hFile, data.m_CurTime.c_str(), sizeof(wchar_t) * dwLen, &dwByte, nullptr);

	Write_Value(hFile, data.m_CurScene, dwByte);
	Write_Value(hFile, data.m_iHp, dwByte);
	Write_Value(hFile, data.m_iCoins, dwByte);
}

void CSaveMgr::Write_EventData(HANDLE hFile, const EVENTDATA& data, DWORD& dwByte)
{
	Write_Value(hFile, data.m_bGetFlower, dwByte);
	Write_Value(hFile, data.m_bKillMonsters, dwByte);
	Write_Value(hFile, data.m_bOpen4Stage, dwByte);
}

void CSaveMgr::Read_SaveData(HANDLE hFile, SAVEDATA& data, DWORD& dwByte)
{
	DWORD dwLen = data.m_CurTime.length();
	ReadFile(hFile, &data.m_CurTime[0], sizeof(wchar_t) * dwLen, &dwByte, nullptr);


	Read_Value(hFile, data.m_CurScene, dwByte);
	Read_Value(hFile, data.m_iHp, dwByte);
	Read_Value(hFile, data.m_iCoins, dwByte);
}

void CSaveMgr::Read_EventData(HANDLE hFile, EVENTDATA& data, DWORD& dwByte)
{
	Read_Value(hFile, data.m_bGetFlower, dwByte);
	Read_Value(hFile, data.m_bKillMonsters, dwByte);
	Read_Value(hFile, data.m_bOpen4Stage, dwByte);

}

void CSaveMgr::Apply_Event(const EVENTDATA& data)
{
	CStageManager::Get_Instance()->Set_GetFlower(data.m_bGetFlower);
	CStageManager::Get_Instance()->Set_KillAllMonsters(data.m_bKillMonsters);
	CStageManager::Get_Instance()->Set_Open4Stage(data.m_bOpen4Stage);

}

TCHAR* CSaveMgr::Make_SavePath(int _iIdx)
{
	TCHAR szFilePath[MAX_PATH] = L"";
	wsprintf(szFilePath, L"../Save/Save%d.dat", _iIdx + 1);
	return szFilePath;
}