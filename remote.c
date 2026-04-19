#define WIN32_LEAN_AND_MEAN

#include <stdio.h>
#include <Windows.h>
#include <string.h>
#include <stdlib.h>
#include <winsock2.h>

#define PORT 12345
#define DEFAULT_BUFLEN 512

enum RunMode {
    Server,
    Client,
};

enum RunMode mode = -1;

int main(int argc, char *argv[])
{
    if (argc >= 2)
    {
        if (strcmp(argv[1], "--server") == 0)
        {
            printf("mode: server");
            mode = Server;
        } else if (strcmp(argv[1], "--client") == 0)
        {
            printf("mode: client");
            mode = Client;
        }
    }
    else
    {
        printf("usage: remote --server | --client\n");
        exit(1);
    }

    if (mode == Server)
    {
        printf("[server] wait for client connect......");
        WSADATA WsaData;
        int iResult;

        SOCKET ListenSocket = INVALID_SOCKET;
        SOCKET ClientSocket = INVALID_SOCKET;

        struct addrinfo hints;
        struct addrinfo *result = NULL;

        char recvbuf[DEFAULT_BUFLEN];
        int recvbuflen = DEFAULT_BUFLEN;

        if (WSAStartup(MAKEWORD(2, 2), &WsaData) != 0)
        {
            printf("win socket start failed!");
            exit(1);
        }

        ZeroMemory(&hints, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_protocol = IPPROTO_TCP;
        hints.ai_flags = AI_PASSIVE;

        if (getaddrinfo(NULL, PORT, &hints, &result) != 0)
        {
            printf("getaddrinfo failed!");
            WSACleanup();
            exit(1);
        }

        ListenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
        if (ListenSocket == INVALID_SOCKET)
        {
            printf("ListenSocket failed!");
            freeaddrinfo(result);
            WSACleanup();
            exit(1);
        }

        if (bind(ListenSocket, result->ai_addr, (int)result->ai_addrlen) == SOCKET_ERROR)
        {
            printf("bind failed!");
            freeaddrinfo(result);
            closesocket(ListenSocket);
            WSACleanup();
            exit(1);
        }

        freeaddrinfo(result);

        if (listen(ListenSocket, SOMAXCONN) == SOCKET_ERROR)
        {
            printf("listen failed!");
            closesocket(ListenSocket);
            WSACleanup();
            exit(1);
        }
        
        ClientSocket = accept(ListenSocket, NULL, NULL);
        if (ClientSocket == INVALID_SOCKET)
        {
            printf("accept failed!");
            closesocket(ListenSocket);
            WSACleanup();
            exit(1);
        }

        closesocket(ListenSocket);

        do
            {
                iResult = recv(ClientSocket, recvbuf, recvbuflen, 0);
                if (iResult > 0)
                {
                    printf("Bytes received!");
                }
                else if (iResult == 0)
                {
                    printf("connection closing!");
                } else
                {
                    printf("recv failed!");
                    closesocket(ClientSocket);
                    WSACleanup();
                    exit(1);
                }
            }
        while (iResult > 0);

        if (shutdown(ClientSocket, SD_SEND) == SOCKET_ERROR)
        {
            printf("shutdown failed!");
            closesocket(ClientSocket);
            WSACleanup();
            exit(1);
        }

        closesocket(ClientSocket);
        WSACleanup();
        exit(0);
    }

    if (mode == Client)
    {
        int init_res = init_client_window();
        if (init_res != 0)
        {
            printf("init client window failed");
            exit(1);
        }
    }

    return 0;
}

LRESULT ClientWindowCallback(
                           HWND Window,
                           UINT Message,
                           WPARAM WParam,
                           LPARAM LParam)
{
    
    LRESULT Result = 0;
    switch(Message)
    {
        case WM_SIZE:
        {
            OutputDebugStringA("WM_SIZE\n");
        } break;

        case WM_DESTROY:
        {
            OutputDebugStringA("WM_DESTROY\n");
        } break;

        case WM_CLOSE:
        {
            OutputDebugStringA("WM_CLOSE\n");
        } break;

        case WM_ACTIVATEAPP:
        {
            OutputDebugStringA("WM_ACTIVATEAPP\n");
        } break;

        case WM_PAINT:
        {
            PAINTSTRUCT Paint;

            HDC DeviceContext = BeginPaint(Window, &Paint);
            int X = Paint.rcPaint.left;
            int Y = Paint.rcPaint.top;
            int Width = Paint.rcPaint.right - Paint.rcPaint.left;
            int Height = Paint.rcPaint.bottom - Paint.rcPaint.top;
            static DWORD Operation = WHITENESS;
            PatBlt(DeviceContext, X, Y, Width, Height, Operation);
            if (Operation == WHITENESS)
            {
                Operation = BLACKNESS;
            }
            else
            {
                Operation = WHITENESS;
            }
            EndPaint(Window, &Paint);
        } break;

        default:
        {
            Result = DefWindowProc(Window, Message, WParam, LParam);
        } break;
    }

    return Result;
}

int init_client_window(void) {
    WNDCLASSEXA WindowClass = {
        sizeof(WNDCLASSEXA),  // cbSize
        CS_HREDRAW | CS_VREDRAW, // style
        ClientWindowCallback,              // lpfnWndProc
        0,                    // cbClsExtra
        0,                    // cbWndExtra
        GetModuleHandleA(NULL),// hInstance
        NULL,                 // hIcon
        LoadCursorA(NULL, IDC_ARROW), // hCursor
        (HBRUSH)(COLOR_WINDOW + 1),   // hbrBackground
        NULL,                 // lpszMenuName
        "RemoteClientClass",  // lpszClassName
        NULL                  // hIconSm
    };

    if (!RegisterClassEx(&WindowClass))
    {
        printf("regist window class failed");
        return -1;
    };

    HWND hwndWindowHandle = CreateWindowExA(
                                0,
                                "RemoteClientClass",
                                "Remote Client",
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                CW_USEDEFAULT,
                                CW_USEDEFAULT,
                                800,
                                600,
                                NULL,
                                NULL,
                                GetModuleHandleA(NULL),
                                NULL
                                );

    if (!hwndWindowHandle)
    {
        printf("create window failed");
        return -1;
    }
    else
    {
        MSG msg;
        while(GetMessage(&msg, 0, 0, 0))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    // ShowWindow(WindowHandle, SW_SHOW);
    // UpdateWindow(WindowHandle);

    return 0;
}
