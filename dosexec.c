#include <windows.h>

#define APP_NAME "DosExec"

// Drive buttons control IDs: 100..125 for drives A..Z
#define IDC_DRIVE_BASE  100

// Button pixel metrics
#define DRIVE_BTN_W   32
#define DRIVE_BTN_H   24
#define DRIVE_BTN_X   4
#define DRIVE_BTN_Y   4
#define DRIVE_BTN_GAP 4

// Create a button for every drive present on the system
static void CreateDriveButtons(HWND hWnd, HINSTANCE hInstance)
{
  int  drive;
  int  x = DRIVE_BTN_X;
  char label[3];

  label[1] = ':';
  label[2] = '\0';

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
}

LONG FAR PASCAL __export WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
  switch (msg)
  {
    case WM_CREATE:
      CreateDriveButtons(hWnd, ((LPCREATESTRUCT)lParam)->hInstance);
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

  ShowWindow(hWnd, nCmdShow);
  UpdateWindow(hWnd);

  while (GetMessage(&msg, NULL, 0, 0))
  {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }

  return (int)msg.wParam;
}
