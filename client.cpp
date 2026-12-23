#include <iostream>
#include <vector>
#include <string>
#include <cstdint>
#include <winsock2.h>
#include <opencv2/opencv.hpp>
#include <windows.h>

using namespace std;
using namespace cv;

int port = 54000;
int sizeIm = 4;
int sizeF = 1;
string IP = "127.0.0.1";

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

int main() {

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cout << "Ошибка Winsock" << endl;
        return 1;
    }

    string fileName;
    cout << "Введите путь к PNG изображению: ";
    getline(cin, fileName);
    Mat image = imread(fileName);
    if (image.empty()) {
        cout << "Не удалось загрузить изображение" << endl;
        WSACleanup();
        return 1;
    }

    cout << "Выберите фильтр:" << endl;
    cout << "1 - Черно-белый" << endl;
    cout << "2 - Размытие" << endl;
    cout << "3 - Инверсия" << endl;

    int filterNumber;
    cin >> filterNumber;
    if (filterNumber < 1 || filterNumber > 3) {
        cout << "Неверный номер фильтра" << endl;
        WSACleanup();
        return 1;
    }

    vector<uchar> PreparedImage;
    if (imencode(".png", image, PreparedImage) == 0) {
        cout << "Ошибка подготовки изображения" << endl;
        WSACleanup();
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (clientSocket == INVALID_SOCKET) {
        cout << "Ошибка создания сокета" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverData = {};
    serverData.sin_family = AF_INET;
    serverData.sin_port = htons(port);
    serverData.sin_addr.s_addr = inet_addr(IP.c_str());

    if (connect(clientSocket, (sockaddr*)&serverData, sizeof(serverData)) == SOCKET_ERROR) {
        cout << "Не удалось подключиться к серверу" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    uint8_t filter = (uint8_t)filterNumber;
    uint32_t imageSize = htonl((uint32_t)PreparedImage.size());
    if ((sendAll(clientSocket, (char*)&filter, sizeF) == 0)|| (sendAll(clientSocket, (char*)&imageSize, sizeIm) == 0) || (sendAll(clientSocket, (char*)PreparedImage.data(), (int)PreparedImage.size()) == 0)) {
        cout << "Ошибка отправки данных" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    uint32_t resultSize;
    if ((recvAll(clientSocket, (char*)&resultSize, sizeIm)) == 0) {
        cout << "Ошибка получения результата" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    resultSize = ntohl(resultSize);
    if (resultSize == 0) {
        cout << "Некорректный размер результата" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    vector<uchar> resultImage(resultSize);
    if ((recvAll(clientSocket, (char*)resultImage.data(), resultSize)) == 0) {
        cout << "Ошибка получения изображения" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    Mat result = imdecode(resultImage, IMREAD_COLOR);
    if (result.empty()) {
        cout << "Ошибка обработки изображения" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }
    imwrite("result.png", result);
    closesocket(clientSocket);
    WSACleanup();
    return 0;
}