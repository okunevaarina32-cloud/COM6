#include <iostream>
#include <vector>
#include <cstdint>
#include <winsock2.h>
#include <opencv2/opencv.hpp>
#include <windows.h>

using namespace std;
using namespace cv;

int port = 54000;
int sizeIm = 4;
int sizeF = 1;

bool recvAll(SOCKET sock, char* data, int size) {
    int received = 0;
    while (received < size) {
        int result = recv(sock, data + received, size - received, 0);
        if (result <= 0)
            return 0;
        received += result;
    }
    return 1;
}

bool sendAll(SOCKET sock, char* data, int size) {
    int sent = 0;
    while (sent < size) {
        int result = send(sock, data + sent, size - sent, 0);
        if (result <= 0)
            return 0;
        sent += result;
    }
    return 1;
}

Mat blackWhite(Mat image) {
    Mat result;
    cvtColor(image, result, COLOR_BGR2GRAY);
    return result;
}

Mat blurImage(Mat image) {
    Mat result;
    blur(image, result, Size(15, 15));
    return result;
}

Mat invertImage(Mat image) {
    Mat result;
    bitwise_not(image, result);
    return result;
}

int main() {

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cout << "Ошибка Winsock" << endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
      if (serverSocket == INVALID_SOCKET) {
        cout << "Ошибка создания сокета" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverData = {};
    serverData.sin_family = AF_INET;
    serverData.sin_port = htons(port);
    serverData.sin_addr.s_addr = INADDR_ANY;

    if (::bind(serverSocket, (sockaddr*)&serverData, sizeof(serverData)) == SOCKET_ERROR) {
        cout << "Ошибка bind" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        cout << "Ошибка listen" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Сервер запущен" << endl;

    int command = 1;
    while (command != 0) {
        cout << "Введите 0 для завершения сервера или 1 для продолжения: ";
        cin >> command;
        if (command == 0)
            break;

        SOCKET clientSocket = accept(serverSocket, NULL, NULL);
        if (clientSocket == INVALID_SOCKET)
            continue;

        uint8_t filterNumber;
        uint32_t imageSize;
        if ((recvAll(clientSocket, (char*)&filterNumber, sizeF) == 0) || (recvAll(clientSocket, (char*)&imageSize, sizeIm) == 0)) {
            closesocket(clientSocket);
            continue;
        }

        imageSize = ntohl(imageSize);
        if (imageSize == 0) {
            closesocket(clientSocket);
            continue;
        }

        vector<uchar> receivedData(imageSize);
        if (recvAll(clientSocket, (char*)receivedData.data(), imageSize) == 0) {
            closesocket(clientSocket);
            continue;
        }

        Mat image = imdecode(receivedData, IMREAD_COLOR);
        if (image.empty()) {
            closesocket(clientSocket);
            continue;
        }

        Mat result_image;

        if (filterNumber == 1) {
            result_image = blackWhite(image);
        }
        else if (filterNumber == 2) {
            result_image = blurImage(image);
        }
        else if (filterNumber == 3) {
            result_image = invertImage(image);
        }
        else {
            closesocket(clientSocket);
            continue;
        }

        vector<uchar> resultImage;
        if ((imencode(".png", result_image, resultImage)) == 0) {
            closesocket(clientSocket);
            continue;
        }

        uint32_t resultSize = htonl((uint32_t)resultImage.size());
        if ((sendAll(clientSocket, (char*)&resultSize, sizeIm) == 0) || (sendAll(clientSocket, (char*)resultImage.data(), (int)resultImage.size()) == 0)) {
            closesocket(clientSocket);
            continue;
        }
        closesocket(clientSocket);
    }
    closesocket(serverSocket);
    WSACleanup();
    return 0;
}