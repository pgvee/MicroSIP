/* 
 * Copyright (C) 2011-2016 MicroSIP (http://www.microsip.org)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA 
 */

#include "StdAfx.h"
#include "Contacts.h"
#include "microsip.h"
#include "settings.h"
#include <pjsua-lib/pjsua.h>
#include <pjsua-lib/pjsua_internal.h>
#include "mainDlg.h"
#include "utf.h"
#include "langpack.h"

Contacts::Contacts(CWnd* pParent /*=NULL*/)
: CBaseDialog(Contacts::IDD, pParent)
{
	Create (IDD, pParent);
}

Contacts::~Contacts(void)
{
}

BOOL Contacts::OnInitDialog()
{
	CBaseDialog::OnInitDialog();

	AutoMove(IDC_SEARCH_CONTACTS,0,0,100,0);
	AutoMove(IDC_CONTACTS,0,0,100,100);

	TranslateDialog(this->m_hWnd);

	addDlg = new AddDlg(this);
	imageList = new CImageList();
	imageList->Create(16,16,ILC_COLOR32,3,3);
	imageList->SetBkColor(RGB(255, 255, 255));
	imageList->Add(theApp.LoadIcon(IDI_UNKNOWN));
	imageList->Add(theApp.LoadIcon(IDI_OFFLINE));
	imageList->Add(theApp.LoadIcon(IDI_AWAY));
	imageList->Add(theApp.LoadIcon(IDI_ONLINE));
	imageList->Add(theApp.LoadIcon(IDI_ACTIVE));
	imageList->Add(theApp.LoadIcon(IDI_BLANK));
	imageList->Add(theApp.LoadIcon(IDI_BUSY));
	imageList->Add(theApp.LoadIcon(IDI_DEFAULT));

	CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	list->SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_HEADERDRAGDROP);
	list->SetImageList(imageList,LVSIL_SMALL);

	list->InsertColumn(0, _T("Nome"), LVCFMT_LEFT, 120);
	list->InsertColumn(1, _T("Descricao"), LVCFMT_LEFT, 100);
	list->InsertColumn(2, _T("Telefone"), LVCFMT_LEFT, 100);
	list->InsertColumn(3, _T("E-mail"), LVCFMT_LEFT, 120);
	list->InsertColumn(4, _T("Razao Social"), LVCFMT_LEFT, 120);
	list->InsertColumn(5, _T("Documento"), LVCFMT_LEFT, 90);
	list->InsertColumn(6, _T("Cod. Interno"), LVCFMT_LEFT, 80);
	list->InsertColumn(7, _T("Cargo"), LVCFMT_LEFT, 80);
	list->InsertColumn(8, _T("Tipo"), LVCFMT_LEFT, 60);

	ContactsLoad();

	return TRUE;
}

void Contacts::PostNcDestroy()
{
	CBaseDialog::PostNcDestroy();
	if (pj_ready) {
		PresenceUnsubsribe();
	}
	mainDlg->pageContacts=NULL;
	delete imageList;
	delete this;
}

BEGIN_MESSAGE_MAP(Contacts, CBaseDialog)
	ON_BN_CLICKED(IDOK, OnBnClickedOk)
	ON_BN_CLICKED(IDCANCEL, OnBnClickedCancel)
	ON_COMMAND(ID_CALL_PICKUP,OnMenuCallPickup)
	ON_COMMAND(ID_CALL,OnMenuCall)
	ON_COMMAND(ID_CHAT,OnMenuChat)
	ON_COMMAND(ID_ADD,OnMenuAdd)
	ON_COMMAND(ID_EDIT,OnMenuEdit)
	ON_COMMAND(ID_COPY,OnMenuCopy)
	ON_COMMAND(ID_DELETE,OnMenuDelete)
	ON_MESSAGE(WM_CONTEXTMENU,OnContextMenu)
	ON_NOTIFY(NM_DBLCLK, IDC_CONTACTS, &Contacts::OnNMDblclkContacts)
	ON_EN_CHANGE(IDC_SEARCH_CONTACTS, &Contacts::OnEnChangeSearchContacts)
#ifdef _GLOBAL_VIDEO
	ON_COMMAND(ID_VIDEOCALL,OnMenuCallVideo)
#endif
END_MESSAGE_MAP()


void Contacts::OnBnClickedOk()
{
	CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	POSITION pos = list->GetFirstSelectedItemPosition();
	if (pos) {
		DefaultItemAction(list->GetNextSelectedItem(pos));
	}
}

void Contacts::DefaultItemAction(int i)
{
	CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	Contact *pContact = (Contact *) list->GetItemData(i);
	if (pContact->ringing) {
		OnMenuCallPickup();
	} else {
		MessageDlgOpen(accountSettings.singleMode);
	}
}

void Contacts::OnBnClickedCancel()
{
	mainDlg->ShowWindow(SW_HIDE);
}

LRESULT Contacts::OnContextMenu(WPARAM wParam,LPARAM lParam)
{
	int x = GET_X_LPARAM(lParam); 
	int y = GET_Y_LPARAM(lParam); 
	POINT pt = { x, y };
	RECT rc;
	CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	POSITION pos = list->GetFirstSelectedItemPosition();
	int selectedItem = -1;
	if (pos) {
		selectedItem = list->GetNextSelectedItem(pos);
	}
	if (x!=-1 || y!=-1) {
		ScreenToClient(&pt);
		GetClientRect(&rc); 
		if (!PtInRect(&rc, pt)) {
			x = y = -1;
		} 
	} else {
		if (selectedItem != -1) {
			list->GetItemPosition(selectedItem,&pt);
			list->ClientToScreen(&pt);
			x = 40+pt.x;
			y = 8+pt.y;
		} else {
			::ClientToScreen((HWND)wParam, &pt);
			x = 10+pt.x;
			y = 10+pt.y;
		}
	}
	if (x!=-1 || y!=-1) {
		CMenu menu;
		menu.LoadMenu(IDR_MENU_CONTACT);
		CMenu* tracker = menu.GetSubMenu(0);
		TranslateMenu(tracker->m_hMenu);
		if ( selectedItem != -1 ) {
			Contact *pContact = (Contact *) list->GetItemData(selectedItem);
			if (pContact->ringing) {
				tracker->InsertMenu(ID_CALL,0,ID_CALL_PICKUP,Translate(_T("Call pickup")));
			}
			tracker->EnableMenuItem(ID_CALL, FALSE);
#ifdef _GLOBAL_VIDEO
			tracker->EnableMenuItem(ID_VIDEOCALL, FALSE);
#endif
			tracker->EnableMenuItem(ID_CHAT, FALSE);
			tracker->EnableMenuItem(ID_EDIT, FALSE);
			tracker->EnableMenuItem(ID_COPY, FALSE);
			tracker->EnableMenuItem(ID_DELETE, FALSE);
		} else {
			tracker->EnableMenuItem(ID_CALL, TRUE);
#ifdef _GLOBAL_VIDEO
			tracker->EnableMenuItem(ID_VIDEOCALL, TRUE);
#endif
			tracker->EnableMenuItem(ID_CHAT, TRUE);
			tracker->EnableMenuItem(ID_EDIT, TRUE);
			tracker->EnableMenuItem(ID_COPY, TRUE);
			tracker->EnableMenuItem(ID_DELETE, TRUE);
		}
		tracker->TrackPopupMenu( 0, x, y, this );
		return TRUE;
	}
	return DefWindowProc(WM_CONTEXTMENU,wParam,lParam);
}

void Contacts::MessageDlgOpen(BOOL isCall, BOOL hasVideo)
{
	CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	POSITION pos = list->GetFirstSelectedItemPosition();
	if (pos) {
		int i = list->GetNextSelectedItem(pos);
		Contact *pContact = (Contact *) list->GetItemData(i);
		mainDlg->messagesDlg->AddTab(FormatNumber(pContact->number), pContact->name, TRUE, NULL, isCall && accountSettings.singleMode);
		if (isCall)
		{
			mainDlg->messagesDlg->Call(hasVideo);
		}
	}
}

void Contacts::OnNMDblclkContacts(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
	if (pNMItemActivate->iItem!=-1) {
		DefaultItemAction(pNMItemActivate->iItem);
	}
	*pResult = 0;
}

void Contacts::OnMenuCallPickup()
{
	CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	POSITION pos = list->GetFirstSelectedItemPosition();
	if (pos) {
		int i = list->GetNextSelectedItem(pos);
		Contact *pContact = (Contact *) list->GetItemData(i);
		mainDlg->messagesDlg->CallMake(_T("**")+pContact->number);
	}
}

void Contacts::OnMenuCall()
{
	MessageDlgOpen(TRUE);
}

#ifdef _GLOBAL_VIDEO
void Contacts::OnMenuCallVideo()
{
	MessageDlgOpen(TRUE, TRUE);
}
#endif

void Contacts::OnMenuChat()
{
	MessageDlgOpen();
}

void Contacts::OnMenuAdd()
{
	if (!addDlg->IsWindowVisible()) {
		addDlg->ShowWindow(SW_SHOW);
	} else {
		addDlg->SetForegroundWindow();
	}
	addDlg->listIndex = -1;
	addDlg->GetDlgItem(IDC_EDIT_NUMBER)->SetWindowText(_T(""));
	addDlg->GetDlgItem(IDC_EDIT_NAME)->SetWindowText(_T(""));
	addDlg->GetDlgItem(IDC_EDIT_EMAIL_CONTACT)->SetWindowText(_T(""));
	addDlg->GetDlgItem(IDC_EDIT_DESCRIPTION)->SetWindowText(_T(""));
	addDlg->GetDlgItem(IDC_EDIT_CONTACT_TYPE)->SetWindowText(_T(""));
	addDlg->GetDlgItem(IDC_EDIT_INTERNAL_CODE)->SetWindowText(_T(""));
	addDlg->GetDlgItem(IDC_EDIT_CORPORATE_NAME)->SetWindowText(_T(""));
	addDlg->GetDlgItem(IDC_EDIT_POSITION)->SetWindowText(_T(""));
	addDlg->GetDlgItem(IDC_EDIT_DOCUMENT)->SetWindowText(_T(""));
	((CButton *)addDlg->GetDlgItem(IDC_PRESENCE))->SetCheck(0);
	addDlg->GetDlgItem(IDC_EDIT_NUMBER)->SetFocus();
}

void Contacts::OnMenuEdit()
{
	OnMenuAdd();
	CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	POSITION pos = list->GetFirstSelectedItemPosition();
	int i = list->GetNextSelectedItem(pos);
	addDlg->listIndex = i;

	Contact *pContact = (Contact *) list->GetItemData(i);
	addDlg->GetDlgItem(IDC_EDIT_NUMBER)->SetWindowText(pContact->number);
	addDlg->GetDlgItem(IDC_EDIT_NAME)->SetWindowText(pContact->name);
	addDlg->GetDlgItem(IDC_EDIT_EMAIL_CONTACT)->SetWindowText(pContact->email);
	addDlg->GetDlgItem(IDC_EDIT_DESCRIPTION)->SetWindowText(pContact->description);
	addDlg->GetDlgItem(IDC_EDIT_CONTACT_TYPE)->SetWindowText(pContact->contactType);
	addDlg->GetDlgItem(IDC_EDIT_INTERNAL_CODE)->SetWindowText(pContact->internalCode);
	addDlg->GetDlgItem(IDC_EDIT_CORPORATE_NAME)->SetWindowText(pContact->corporateName);
	addDlg->GetDlgItem(IDC_EDIT_POSITION)->SetWindowText(pContact->position);
	addDlg->GetDlgItem(IDC_EDIT_DOCUMENT)->SetWindowText(pContact->document);
	((CButton *)addDlg->GetDlgItem(IDC_PRESENCE))->SetCheck(pContact->presence);
}

void Contacts::OnMenuCopy()
{
	CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	POSITION pos = list->GetFirstSelectedItemPosition();
	if (pos) {
		int i = list->GetNextSelectedItem(pos);
		Contact *pContact = (Contact *) list->GetItemData(i);
		mainDlg->CopyStringToClipboard(pContact->number);
	}
}

void Contacts::OnMenuDelete()
{
	CListCtrl *pList= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	POSITION pos = pList->GetFirstSelectedItemPosition();
	while (pos)	{
		ContactDelete(pList->GetNextSelectedItem(pos),true);
		pos = pList->GetFirstSelectedItemPosition();
	}
	ContactsSave();
}

void Contacts::ContactDelete(int i, bool notSave)
{
	CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	Contact *pContact = (Contact *) list->GetItemData(i);
	PresenceUnsubsribeOne(pContact);
	auto it = std::find(contactsList.begin(), contactsList.end(), pContact);
	if (it != contactsList.end()) contactsList.erase(it);
	delete pContact;
	list->DeleteItem(i);
	if (!notSave) {
		ContactsSave();
	}
}

void Contacts::ContactClear()
{
	CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	list->DeleteAllItems();
	for (Contact* p : contactsList) delete p;
	contactsList.clear();
}

void Contacts::UpdateListItem(CListCtrl* list, int i, Contact* pContact)
{
	list->SetItemText(i, 0, pContact->name);
	list->SetItemText(i, 1, pContact->description);
	list->SetItemText(i, 2, pContact->number);
	list->SetItemText(i, 3, pContact->email);
	list->SetItemText(i, 4, pContact->corporateName);
	list->SetItemText(i, 5, pContact->document);
	list->SetItemText(i, 6, pContact->internalCode);
	list->SetItemText(i, 7, pContact->position);
	list->SetItemText(i, 8, pContact->contactType);
}

bool Contacts::MatchesFilter(Contact* pContact)
{
	if (searchText.IsEmpty()) return true;
	CString t;
	t = pContact->name;         t.MakeLower(); if (t.Find(searchText) >= 0) return true;
	t = pContact->number;       t.MakeLower(); if (t.Find(searchText) >= 0) return true;
	t = pContact->email;        t.MakeLower(); if (t.Find(searchText) >= 0) return true;
	t = pContact->description;  t.MakeLower(); if (t.Find(searchText) >= 0) return true;
	t = pContact->contactType;  t.MakeLower(); if (t.Find(searchText) >= 0) return true;
	t = pContact->internalCode; t.MakeLower(); if (t.Find(searchText) >= 0) return true;
	t = pContact->corporateName;t.MakeLower(); if (t.Find(searchText) >= 0) return true;
	t = pContact->position;     t.MakeLower(); if (t.Find(searchText) >= 0) return true;
	t = pContact->document;     t.MakeLower(); if (t.Find(searchText) >= 0) return true;
	return false;
}

void Contacts::RefreshList()
{
	CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	list->DeleteAllItems();
	for (Contact* pContact : contactsList) {
		if (MatchesFilter(pContact)) {
			int i = list->InsertItem(LVIF_TEXT|LVIF_PARAM|LVIF_IMAGE, list->GetItemCount(),
				pContact->name, 0, 0, pContact->image, (LPARAM)pContact);
			UpdateListItem(list, i, pContact);
		}
	}
}

void Contacts::OnEnChangeSearchContacts()
{
	GetDlgItem(IDC_SEARCH_CONTACTS)->GetWindowText(searchText);
	searchText.MakeLower();
	RefreshList();
}

bool Contacts::ContactAdd(Contact contact, BOOL save, BOOL fromDirectory)
{
	if (contact.name.IsEmpty()) {
		contact.name = contact.number;
	}
	if (fromDirectory || save) {
		for (Contact* pContact : contactsList) {
			if (pContact->number == contact.number) {
				pContact->candidate = FALSE;
				bool changed = false;
				if (!contact.name.IsEmpty() && contact.name != pContact->name) {
					pContact->name = contact.name;
					changed = true;
				}
				if (contact.presence != -1 && contact.presence != pContact->presence) {
					pContact->presence = contact.presence;
					if (contact.presence > 0) {
						PresenceSubsribeOne(pContact);
					}
					changed = true;
				}
				if (!fromDirectory && contact.directory != -1 && contact.directory != pContact->directory) {
					pContact->directory = contact.directory;
					changed = true;
				}
				if (save && changed) {
					RefreshList();
					ContactsSave();
				}
				return changed;
			}
		}
	}
	Contact *pContact = new Contact(contact);
	contactsList.push_back(pContact);
	if (MatchesFilter(pContact)) {
		CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
		int i = list->InsertItem(LVIF_TEXT|LVIF_PARAM|LVIF_IMAGE, list->GetItemCount(),
			pContact->name, 0, 0, 7, (LPARAM)pContact);
		UpdateListItem(list, i, pContact);
	}
	if (save) {
		ContactsSave();
	}
	if (save || fromDirectory) {
		PresenceSubsribeOne(pContact);
	}
	return true;
}

void Contacts::ContactsSave()
{
	CXMLFile xmlFile;
	CXMLElement* xmlRoot = new CXMLElement();
	xmlRoot->Create(_T("XML:ROOT"), XET_TAG);
	CXMLElement* xmlContacts = new CXMLElement();
	xmlContacts->Create(_T("contacts"), XET_TAG);
	xmlRoot->AppendChild(xmlContacts);

	auto saveAttr = [](CXMLElement* xmlContact, const TCHAR* attrName, CString value) {
		CXMLElement* xmlAttr = new CXMLElement();
		xmlAttr->Create(attrName, XET_ATTRIBUTE);
		xmlAttr->SetValue(AnsiToUnicode(Utf8EncodeUcs2(XMLEntityEncode(value))).GetBuffer());
		xmlContact->AppendChild(xmlAttr);
	};

	for (Contact* pContact : contactsList) {
		CXMLElement* xmlContact = new CXMLElement();
		xmlContact->Create(_T("contact"), XET_TAG);
		saveAttr(xmlContact, _T("number"),       pContact->number);
		saveAttr(xmlContact, _T("name"),         pContact->name);
		saveAttr(xmlContact, _T("email"),        pContact->email);
		saveAttr(xmlContact, _T("description"),  pContact->description);
		saveAttr(xmlContact, _T("contactType"),  pContact->contactType);
		saveAttr(xmlContact, _T("internalCode"), pContact->internalCode);
		saveAttr(xmlContact, _T("corporateName"),pContact->corporateName);
		saveAttr(xmlContact, _T("position"),     pContact->position);
		saveAttr(xmlContact, _T("document"),     pContact->document);
		CXMLElement* xmlAttr = new CXMLElement();
		xmlAttr->Create(_T("presence"), XET_ATTRIBUTE);
		xmlAttr->SetValue(pContact->presence?_T("1"):_T("0"));
		xmlContact->AppendChild(xmlAttr);
		xmlAttr = new CXMLElement();
		xmlAttr->Create(_T("directory"), XET_ATTRIBUTE);
		xmlAttr->SetValue(pContact->directory?_T("1"):_T("0"));
		xmlContact->AppendChild(xmlAttr);
		xmlContacts->AppendChild(xmlContact);
	}
	xmlFile.SetRoot(xmlRoot);
	CString filename = accountSettings.pathRoaming;
	filename.Append(_T("Contacts.xml"));
	xmlFile.SaveToFile(filename.GetBuffer());
}

void Contacts::ContactsLoad()
{
	CXMLFile xmlFile;
	CString filename = accountSettings.pathRoaming;
	filename.Append(_T("Contacts.xml"));
	if (xmlFile.LoadFromFile(filename.GetBuffer())) {
		CXMLElement *xmlRoot = xmlFile.GetRoot();
		CXMLElement *xmlContacts = xmlRoot->GetFirstChild();
		while (xmlContacts) {
			if (xmlContacts->GetElementType() == XET_TAG) {
				CXMLElement *xmlContact = xmlContacts->GetFirstChild();
				while (xmlContact) {
					if (xmlContact->GetElementType() == XET_TAG) {
						CXMLElement *xmlAttr = xmlContact->GetFirstChild();
						Contact contact;
						CString rab;
						while (xmlAttr) {
							if (xmlAttr->GetElementType() == XET_ATTRIBUTE) {
								CString attrName = xmlAttr->GetElementName();
								CString val = XMLEntityDecode(Utf8DecodeUni(UnicodeToAnsi(xmlAttr->GetValue())));
								if (attrName == _T("number"))        contact.number       = val;
								else if (attrName == _T("name"))     contact.name         = val;
								else if (attrName == _T("email"))    contact.email        = val;
								else if (attrName == _T("description"))  contact.description  = val;
								else if (attrName == _T("contactType"))  contact.contactType  = val;
								else if (attrName == _T("internalCode")) contact.internalCode = val;
								else if (attrName == _T("corporateName"))contact.corporateName= val;
								else if (attrName == _T("position"))     contact.position     = val;
								else if (attrName == _T("document"))     contact.document     = val;
								else if (attrName == _T("presence")) {
									rab = xmlAttr->GetValue();
									contact.presence = rab==_T("1");
								} else if (attrName == _T("directory")) {
									rab = xmlAttr->GetValue();
									contact.directory = rab==_T("1");
								}
							}
							xmlAttr = xmlContact->GetNextChild();
						}
						if (!contact.number.IsEmpty()) {
							ContactAdd(contact, FALSE);
						}
					}
					xmlContact = xmlContacts->GetNextChild();
				}
			}
			xmlContacts = xmlRoot->GetNextChild();
		}
	} else {
		CString key;
		CString val;
		LPTSTR ptr = val.GetBuffer(255);
		int i=0;
		while (TRUE) {
			key.Format(_T("%d"),i);
			if (GetPrivateProfileString(_T("Contacts"), key, NULL, ptr, 256, accountSettings.iniFile)) {
				CString number;
				CString name;
				BOOL presence;
				BOOL directory;
				ContactDecode(ptr, number, name, presence, directory);
				Contact c;
				c.number = number;
				c.name = name;
				c.presence = presence;
				c.directory = directory;
				ContactAdd(c, FALSE);
			} else {
				break;
			}
			i++;
		}
		WritePrivateProfileSection(_T("Contacts"),  NULL, accountSettings.iniFile);
		ContactsSave();
	}
}

void Contacts::ContactDecode(CString str, CString &number, CString &name, BOOL &presence, BOOL &fromDirectory)
{
	CString rab;
	int begin;
	int end;
	begin = 0;
	end = str.Find(';', begin);
	if (end != -1)
	{
		number=str.Mid(begin, end-begin);
		begin = end + 1;
		end = str.Find(';', begin);
		if (end != -1)
		{
			name=str.Mid(begin, end-begin);
			begin = end + 1;
			end = str.Find(';', begin);
			if (end != -1)
			{
				rab=str.Mid(begin, end-begin);
				presence = rab == _T("1");
				begin = end + 1;
				end = str.Find(';', begin);
				if (end != -1)
				{
					rab=str.Mid(begin, end-begin);
					fromDirectory = rab == _T("1");
				} else 
				{
					rab=str.Mid(begin);
					fromDirectory = rab == _T("1");
				}
			} else 
			{
				rab=str.Mid(begin);
				presence = rab == _T("1");
				fromDirectory = FALSE;
			}
		} else 
		{
			name = str.Mid(begin);
			presence = FALSE;
			fromDirectory = FALSE;
		}
	} else 
	{
		number=str;
		name = number;
		presence = FALSE;
		fromDirectory = FALSE;
	}
}

CString Contacts::GetNameByNumber(CString number)
{
	CString sipURI = GetSIPURI(number);
	for (Contact* pContact : contactsList) {
		if (GetSIPURI(pContact->number) == sipURI) {
			return pContact->name;
		}
	}
	return _T("");
}

void Contacts::PresenceSubsribeOne(Contact *pContact)
{
	if (isSubscribed && pContact->presence)
	{
		pjsua_buddy_id p_buddy_id;
		pjsua_buddy_config buddy_cfg;
		pjsua_buddy_config_default(&buddy_cfg);
		buddy_cfg.subscribe=PJ_TRUE;
		buddy_cfg.uri = StrToPjStr(GetSIPURI(pContact->number));
		buddy_cfg.user_data = (void *)pContact;
		pjsua_buddy_add(&buddy_cfg, &p_buddy_id);
	}
}

void Contacts::PresenceUnsubsribeOne(Contact *pContact)
{
	if (isSubscribed)
	{
		pjsua_buddy_id ids[PJSUA_MAX_BUDDIES];
		unsigned count = PJSUA_MAX_BUDDIES;
		pjsua_enum_buddies(ids,&count);
		for (unsigned i=0;i<count;i++)
		{
			if ((Contact *)pjsua_buddy_get_user_data(ids[i])==pContact)
			{
				pjsua_buddy_del(ids[i]);
				break;
			}
		}
	}
}

void Contacts::PresenceSubsribe()
{
	if (!isSubscribed)
	{
		isSubscribed=TRUE;
		for (Contact* pContact : contactsList) {
			PresenceSubsribeOne(pContact);
		}
	}
}

void Contacts::PresenceUnsubsribe()
{
	pjsua_buddy_id ids[PJSUA_MAX_BUDDIES];
	unsigned count = PJSUA_MAX_BUDDIES;
	pjsua_enum_buddies(ids,&count);
	for (unsigned i=0;i<count;i++)
	{
		pjsua_buddy_del(ids[i]);
	}
	if (::IsWindow(this->m_hWnd)) {
		for (Contact* pContact : contactsList) {
			pContact->image = 7;
		}
		CListCtrl *list= (CListCtrl *)GetDlgItem(IDC_CONTACTS);
		int n = list->GetItemCount();
		for (int i=0; i<n; i++) {
			list->SetItem(i, 0, LVIF_IMAGE, 0, 7, 0, 0, 0);
		}
	}
	isSubscribed=FALSE;
}

void Contacts::SetCanditates()
{
	for (Contact* pContact : contactsList) {
		if (pContact->directory) {
			pContact->candidate = TRUE;
		}
	}
}

int Contacts::DeleteCanditates()
{
	int deleted = 0;
	CListCtrl *list= (CListCtrl*)GetDlgItem(IDC_CONTACTS);
	for (int i = (int)contactsList.size() - 1; i >= 0; i--) {
		if (contactsList[i]->candidate) {
			PresenceUnsubsribeOne(contactsList[i]);
			// remove from list control if visible
			int count = list->GetItemCount();
			for (int j = 0; j < count; j++) {
				if ((Contact*)list->GetItemData(j) == contactsList[i]) {
					list->DeleteItem(j);
					break;
				}
			}
			delete contactsList[i];
			contactsList.erase(contactsList.begin() + i);
			deleted++;
		}
	}
	return deleted;
}


