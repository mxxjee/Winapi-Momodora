#pragma once
class CSaveMgr
{


private:
	CSaveMgr();
	~CSaveMgr();


public:
	void                Initialize();
	TCHAR*				Make_SavePath(int _iIdx);

public:
	void				Set_TargetIdx(int _iIdx) { m_CurIdx = _iIdx; }
	void				Load_FileName(int iIdx);	//슬롯에 표시할 파일이름
	wstring				Get_LoadFileName(int iIdx) { return m_pFileNames[iIdx]; }
	

public:
	void				Save_Data();
	void				Load_Data();		//각 슬롯이 가지고있는 세이브파일 불러오기.
	template			<typename T>
	void				Write_Value(HANDLE& hFile, const T& value,DWORD dwByte)
	{
		WriteFile(hFile, &value, sizeof(T), &dwByte, nullptr);
	}

	template			<typename T>
	void				Read_Value(HANDLE& hFile, T& value, DWORD dwByte)
	{
		ReadFile(hFile, &value, sizeof(T), &dwByte, nullptr);
	}


public:
	SAVEDATA			Load_Game() { return m_pSaveDatas[m_CurIdx]; }

private:
	/*Save & Load 시 사용하는 구조체 만들고 세팅하는 함수*/
	wstring				GetCurrentTimeWstring();
	SAVEDATA			Make_SaveData();
	EVENTDATA			Make_EventData();


	void				Write_SaveData(HANDLE hFile, const SAVEDATA& data,	DWORD& dwByte);
	void				Write_EventData(HANDLE hFile, const EVENTDATA& data, DWORD& dwByte);

	void				Read_SaveData(HANDLE hFile, SAVEDATA& data, DWORD& dwByte);
	void				Read_EventData(HANDLE hFile, EVENTDATA& data, DWORD& dwByte);


	void				Apply_Event(const EVENTDATA& data);


public:
	static CSaveMgr*	Get_Instance()
	{
		if (!m_pInstance)
		{
			m_pInstance = new CSaveMgr;
		}

		return m_pInstance;
	}

	static void			Destroy_Instance()
	{
		if (m_pInstance)
		{
			delete m_pInstance;
			m_pInstance = nullptr;
		}
	}

private:
	int					m_CurIdx;		//현재 선택한 슬롯번호
	vector<SAVEDATA>	m_pSaveDatas;
	wstring				m_pFileNames[3];
private:
	static CSaveMgr* m_pInstance;

};

