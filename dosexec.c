#include <windows.h>
#include <direct.h>     // _chdir, _chdrive, _getcwd, _getdrive
#include <stdlib.h>     // _MAX_PATH, _MAX_DRIVE

#define APP_NAME "DosExec"

// Drive buttons control IDs: 100..125 for drives A..Z
#define IDC_DRIVE_BASE  100
// Current path label control ID
#define IDC_PATH_LABEL  126
// File list box control ID
#define IDC_FILELISTBOX 127
// Enter key control ID
#define IDC_DESCEND     128
// Backspace key control ID
#define IDC_ASCEND      129

// Button pixel metrics
#define DRIVE_BTN_W   32
#define DRIVE_BTN_H   24
#define DRIVE_BTN_X   4
#define DRIVE_BTN_Y   4
#define DRIVE_BTN_GAP 4
#define FILELIST_TOP  (DRIVE_BTN_Y + DRIVE_BTN_H + DRIVE_BTN_GAP)

// Current drive index
static int  g_curDrive = -1;
// Absolute path to current directory
static char g_curDir[_MAX_PATH] = "";
// Current path label
static HWND g_hPath = NULL;
// Path label's X position
static int  g_pathX = 0;
// File list box
static HWND g_hList = NULL;

// Create user interface controls
static void CreateControls(HWND hWnd, HINSTANCE hInstance)
{
  int  drive;
  int  x = DRIVE_BTN_X;
  char label[_MAX_DRIVE];

  label[1] = ':';
  label[2] = '\0';

  // create a button for every drive present on the system
  for (drive = 0; drive < 26; drive++)
  {
    if (GetDriveType(drive) == 0)
      continue; // drive not present

    label[0] = (char)('a' + drive);
    CreateWindow("BUTTON", label,
                 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                 x, DRIVE_BTN_Y, DRIVE_BTN_W, DRIVE_BTN_H,
                 hWnd, (HMENU)(IDC_DRIVE_BASE + drive),
                 hInstance, NULL);
    x += DRIVE_BTN_W + DRIVE_BTN_GAP;
  }

  // create the current path label
  g_hPath = CreateWindow("STATIC", "",
                         WS_CHILD | WS_VISIBLE | SS_LEFT,
                         x, DRIVE_BTN_Y + 4, 0, DRIVE_BTN_H,
                         hWnd, (HMENU)IDC_PATH_LABEL, hInstance, NULL);
  g_pathX = x; // will need X position on window resize

  // create file list box
  g_hList = CreateWindow("LISTBOX", NULL,
                         WS_CHILD | WS_VISIBLE | WS_BORDER |
                         WS_VSCROLL | WS_HSCROLL |
                         LBS_NOTIFY | LBS_MULTICOLUMN,
                         0, FILELIST_TOP, 0, 0,
                         hWnd, (HMENU)IDC_FILELISTBOX, hInstance, NULL);
}

// Update the directory listing and path label
static void ListDir(void)
{
  if (g_hList)
  {
    // clear first
    SendMessage(g_hList, LB_RESETCONTENT, 0, 0L);
    SendMessage(g_hList, LB_DIR, DDL_READWRITE | DDL_DIRECTORY, (LPARAM)(LPSTR)"*.*");
    // set focus to file list box
    SetFocus(g_hList);
  }

  if (g_hPath)
    // update the path label with new current directory
    SetWindowText(g_hPath, g_curDir);
}

// Select the specified drive and update the UI accordingly
static void SelectDrive(HWND hWnd, int drive)
{
  if (g_curDrive == drive)
    return; // do nothing if the drive is already selected

  if (GetDriveType(drive) == 0)
    return; // do nothing if drive not present

  // change the current drive
  if (_chdrive(drive + 1) != 0)
    return; // do nothing if failed

  // update the current directory
  if (_getcwd(g_curDir, _MAX_PATH) == NULL)
    return; // do nothing if failed

  if (g_curDrive >= 0)
    // remove pressed state from the previously selected drive button
    SendMessage(GetDlgItem(hWnd, IDC_DRIVE_BASE + g_curDrive),
                BM_SETSTATE, FALSE, 0L);

  // set pressed state for the selected drive button
  SendMessage(GetDlgItem(hWnd, IDC_DRIVE_BASE + drive),
              BM_SETSTATE, TRUE, 0L);

  g_curDrive = drive;
  ListDir(); // finally update the UI
}

// Open the currently selected file or directory
static void OpenSelection(HWND hWnd)
{
  char item[15]; // 8.3 filename + square brackets for directories
  int  sel;

  sel = (int)SendMessage(g_hList, LB_GETCURSEL, 0, 0L);
  if (sel == LB_ERR)
    return;
  SendMessage(g_hList, LB_GETTEXT, sel, (LPARAM)(LPSTR)item);

  if (item[0] == '[')
  {
    // it's a directory
    item[lstrlen(item) - 1] = '\0'; // remove the trailing ']'

    // change the current directory skipping the leading '['
    if (_chdir(item + 1) != 0)
      return;

    // update the current directory after changing it
    if (_getcwd(g_curDir, _MAX_PATH) == NULL)
      return;

    ListDir();
  }
  else
  {
    // it's a file
    char path[_MAX_PATH]; // full path to selected file
    lstrcpy(path, g_curDir);
    if (g_curDir[lstrlen(g_curDir) - 1] != '\\')
      lstrcat(path, "\\"); // add path separator if needed
    lstrcat(path, item);
    WinExec(path, SW_SHOWNORMAL); // execute selected file
  }
}

LONG FAR PASCAL __export WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
  switch (msg)
  {
    case WM_CREATE:
      CreateControls(hWnd, ((LPCREATESTRUCT)lParam)->hInstance);
      SelectDrive(hWnd, _getdrive() - 1);
      return 0;

    case WM_COMMAND:
      if (wParam >= IDC_DRIVE_BASE && wParam < IDC_DRIVE_BASE + 26)
      {
        SelectDrive(hWnd, wParam - IDC_DRIVE_BASE);
        return 0;
      }
      else if ((wParam == IDC_FILELISTBOX && HIWORD(lParam) == LBN_DBLCLK) || 
               (wParam == IDC_DESCEND))
      {
        OpenSelection(hWnd);
        return 0;
      }
      else if (wParam == IDC_ASCEND)
      {
        // ascend one level
        if (_chdir("..") == 0 && _getcwd(g_curDir, _MAX_PATH) != NULL)
          ListDir();
        return 0;
      }
      break;

    case WM_SIZE:
      if (g_hPath)
        // from initial X position to the right edge of the window
        MoveWindow(g_hPath, g_pathX, DRIVE_BTN_Y + 4,
                   LOWORD(lParam) - g_pathX, DRIVE_BTN_H, TRUE);
      if (g_hList)
        // fill all remaining space with the file list box
        MoveWindow(g_hList, 0, FILELIST_TOP,
                   LOWORD(lParam), HIWORD(lParam) - FILELIST_TOP, TRUE);
      return 0;

    case WM_SETFOCUS:
      // keep focus on file list box
      if (g_hList)
        SetFocus(g_hList);
      return 0;

    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProc(hWnd, msg, wParam, lParam);
}

int PASCAL WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
  WNDCLASS wc;
  HWND     hWnd;
  HACCEL   hAccel;
  MSG      msg;

  if (!hPrevInstance)
  {
    wc.style         = 0;
    wc.lpfnWndProc   = WndProc;
    wc.cbClsExtra    = 0;
    wc.cbWndExtra    = 0;
    wc.hInstance     = hInstance;
    wc.hIcon         = LoadIcon(hInstance, MAKEINTRESOURCE(1));
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszMenuName  = NULL;
    wc.lpszClassName = APP_NAME;
    if (!RegisterClass(&wc))
      return FALSE;
  }

  hWnd = CreateWindow(APP_NAME, "My DOS Executive", WS_OVERLAPPEDWINDOW,
                      CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                      NULL, NULL, hInstance, NULL);
  if (!hWnd)
    return FALSE;

  hAccel = LoadAccelerators(hInstance, MAKEINTRESOURCE(1));
  ShowWindow(hWnd, nCmdShow);
  UpdateWindow(hWnd);

  while (GetMessage(&msg, NULL, 0, 0))
    if (!TranslateAccelerator(hWnd, hAccel, &msg))
    {
      TranslateMessage(&msg);
      DispatchMessage(&msg);
    }

  return (int)msg.wParam;
}
