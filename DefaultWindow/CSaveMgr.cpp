#include "pch.h"
#include "CSaveMgr.h"
#include "CStageManager.h"
#include "CObj.h"
#include "CCharacter.h"
#include "CInventoryMgr.h"


CSaveMgr* CSaveMgr::m_pInstance = nullptr;


CSaveMgr::CSaveMgr()
	:m_CurIdx(0)
{
	for (int i = 0; i < 3; ++i)
		m_pFileNames[i] = L"";

}

CSaveMgr::~CSaveMgr()
{
}

void CSaveMgr::Initialize()
{
	m_pSaveDatas.reserve(3);

	for (int i = 0; i < 3; ++i)
		m_pSaveDatas.push_back(SAVEDATA());

}


void CSaveMgr::Save_Data()
{
	/*저장한 시각과 플레이어 정보를 저장한다.*/
	HANDLE hFile = CreateFile(Make_SavePath(m_CurIdx+1), GENERIC_WRITE, NULL, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

	//예외처리 : 파일 개방이 제대로 안됐다면
	if (INVALID_HANDLE_VALUE == hFile) return;
	
	DWORD	dwByte(0);
	SAVEDATA	pData		=	Make_SaveData();
	EVENTDATA	pEventData  =	Make_EventData();


	//문자열 길이부터저장
	DWORD dwLen = pData.m_CurTime.length();

	//기본 세이브 데이터
	WriteFile(hFile, &(dwLen), sizeof(DWORD), &dwByte, nullptr);
	WriteFile(hFile, pData.m_CurTime.c_str(), sizeof(wchar_t) * dwLen, &dwByte, nullptr);
	Write_Value(hFile, pData.m_CurScene, dwByte);
	Write_Value(hFile, pData.m_iHp, dwByte);
	Write_Value(hFile, pData.m_iCoins, dwByte);

	//이벤트데이터
	Write_Value(hFile, pEventData.m_bGetFlower, dwByte);
	Write_Value(hFile, pEventData.m_bKillMonsters, dwByte);
	Write_Value(hFile, pEventData.m_bOpen4Stage, dwByte);

	//인벤토리
	CInventoryMgr::Get_Instance()->Save(hFile, pData);
	CloseHandle(hFile);

}

void CSaveMgr::Load_FileName(int iIdx)
{

	HANDLE hFile = CreateFile(Make_SavePath(iIdx+1), GENERIC_READ, NULL, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	//예외처리 : 파일 개방이 제대로 안됐다면
	if (INVALID_HANDLE_VALUE == hFile) return;

	SAVEDATA		pData{};
	DWORD			dwByte(0);
	DWORD			dwLen = 0;

	//문자열 길이부터 읽어오기
	BOOL b = ReadFile(hFile, &dwLen, sizeof(DWORD), &dwByte, nullptr);
	pData.m_CurTime.resize(dwLen);

	b=ReadFile(hFile, &pData.m_CurTime[0], sizeof(wchar_t) * dwLen, &dwByte, nullptr);
	m_pFileNames[iIdx] = pData.m_CurTime;
	CloseHandle(hFile);
	
}

void CSaveMgr::Load_Data()
{
	//저장한 시각과 플레이어정보 읽어오기
	HANDLE hFile = CreateFile(Make_SavePath(m_CurIdx+1), GENERIC_READ, NULL, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	//예외처리 : 파일 개방이 제대로 안됐다면
	if (INVALID_HANDLE_VALUE == hFile) return;

	DWORD			dwByte(0);
	
	SAVEDATA		pData{};
	EVENTDATA		pEventData{};
	DWORD			dwLen=0;

	//문자열 길이부터 읽어오기
	BOOL b=ReadFile(hFile, &dwLen, sizeof(DWORD), &dwByte, nullptr);
	pData.m_CurTime.resize(dwLen);

	while (true)
	{
		b=ReadFile(hFile, &pData.m_CurTime[0], sizeof(wchar_t) * dwLen, &dwByte, nullptr);
		
		//기본 세이브데이터
		Read_Value(hFile, pData.m_CurScene, dwByte);
		Read_Value(hFile, pData.m_iHp, dwByte);
		Read_Value(hFile, pData.m_iCoins, dwByte);

		//이벤트데이터
		Read_Value(hFile, pEventData.m_bGetFlower, dwByte);
		Read_Value(hFile, pEventData.m_bKillMonsters, dwByte);
		Read_Value(hFile, pEventData.m_bOpen4Stage, dwByte);

		//인벤토리읽어오기.
		CInventoryMgr::Get_Instance()->Load(hFile, pData);
		CInventoryMgr::Get_Instance()->Set_CoinCount(pData.m_iCoins);
		if (dwByte == 0) break;

		m_pSaveDatas[m_CurIdx] = pData;
		Apply_Event(pEventData);
	}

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
	Data.m_CurTime =	GetCurrentTimeWstring();
	Data.m_CurScene =	CStageManager::Get_Instance()->GetCurSceneID();

	CCharacter* pCharacter = dynamic_cast<CCharacter*>(CStageManager::Get_Instance()->GetPlayer());
	CheckNull(pCharacter);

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