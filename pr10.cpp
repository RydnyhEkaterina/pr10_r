#include <iostream>
#include <windows.h>
#include <conio.h>
#include <cmath>

volatile long long iterations[3] = { 0 };
volatile bool g_exit = false;

DWORD WINAPI CounterThread(LPVOID) {
    long long count = 0;
    while (!g_exit) {
        count++;
        iterations[0]++;
        volatile long dummy = 0;
        for (int i = 0; i < 1000; ++i) dummy += i;
        Sleep(1);
    }
    return 0;
}

DWORD WINAPI FibonacciThread(LPVOID) {
    long long a = 0, b = 1;
    while (!g_exit) {
        long long next = a + b;
        a = b;
        b = next;
        iterations[1]++;
        volatile long dummy = 0;
        for (int i = 0; i < 1000; ++i) dummy += i;
        Sleep(1);
    }
    return 0;
}

DWORD WINAPI FactorialThread(LPVOID) {
    int n = 1; 
    while (!g_exit) {
        long long fact = 1;
        int temp = n;
        while (temp > 1 && fact < LLONG_MAX / temp) { 
            fact *= temp;
            temp--;
        }
        if (temp > 1) {
            n = 1;
        }

        iterations[2]++;
        n++;
        if (n > 20) n = 1;

        volatile long dummy = 0;
        for (int i = 0; i < 1000; ++i) dummy += i;
        Sleep(1);
    }
    return 0;
}

DWORD WINAPI StressThread(LPVOID lpParam) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    Sleep(5000); 

    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);

    while (!g_exit) {
        volatile long long sum = 0;
        for (long long i = 1; i <= 1000000; ++i) {
            sum += i * i;
        }
        Sleep(1);
    }
    return 0;
}

const char* PriorityToString(int prio) {
    switch (prio) {
    case THREAD_PRIORITY_TIME_CRITICAL:    return "TIME_CRITICAL";
    case THREAD_PRIORITY_HIGHEST:          return "HIGHEST";
    case THREAD_PRIORITY_ABOVE_NORMAL:     return "ABOVE_NORMAL";
    case THREAD_PRIORITY_NORMAL:           return "NORMAL";
    case THREAD_PRIORITY_BELOW_NORMAL:     return "BELOW_NORMAL";
    case THREAD_PRIORITY_LOWEST:           return "LOWEST";
    case THREAD_PRIORITY_IDLE:             return "IDLE";
    default:                               return "CUSTOM";
    }
}

int main() {
    setlocale(LC_ALL, "Russian");

    HANDLE hThreads[3];
    hThreads[0] = CreateThread(nullptr, 0, CounterThread, nullptr, 0, nullptr);
    hThreads[1] = CreateThread(nullptr, 0, FibonacciThread, nullptr, 0, nullptr);
    hThreads[2] = CreateThread(nullptr, 0, FactorialThread, nullptr, 0, nullptr);

    if (!hThreads[0] || !hThreads[1] || !hThreads[2]) {
        std::cerr << "Ошибка создания потоков!\n";
        return 1;
    }

    SetThreadPriority(hThreads[0], THREAD_PRIORITY_ABOVE_NORMAL); 
    SetThreadPriority(hThreads[1], THREAD_PRIORITY_BELOW_NORMAL); 
    SetThreadPriority(hThreads[2], THREAD_PRIORITY_HIGHEST);      

    HANDLE hStressThread = nullptr;
    bool stressRunning = false;

    std::cout << "Программа запущена. Потоки работают...\n";
    Sleep(2000);

    while (true) {
        system("cls");

        std::cout << "=== Статистика итераций ===\n";
        std::cout << "[0] Counter:      " << iterations[0] << " (приоритет: "
            << PriorityToString(GetThreadPriority(hThreads[0])) << ")\n";
        std::cout << "[1] Fibonacci:    " << iterations[1] << " (приоритет: "
            << PriorityToString(GetThreadPriority(hThreads[1])) << ")\n";
        std::cout << "[2] Factorial:    " << iterations[2] << " (приоритет: "
            << PriorityToString(GetThreadPriority(hThreads[2])) << ")\n";
        std::cout << "[3] Нагрузчик:    " << (stressRunning ? "РАБОТАЕТ" : "остановлен") << "\n\n";

        std::cout << "=== Управление ===\n";
        std::cout << "0/1/2 — выбрать поток и изменить приоритет\n";
        std::cout << "4 — запустить/остановить Нагрузчик\n";
        std::cout << "Esc — выход\n\n";

        std::cout << "Ваш выбор: ";

        if (_kbhit()) {
            int key = _getch();
            if (key == 27) { 
                break;
            }

            if (key >= '0' && key <= '2') {
                int threadIndex = key - '0';
                std::cout << "\nВыберите приоритет для потока " << threadIndex << ":\n";
                std::cout << "1 - IDLE\n";
                std::cout << "2 - LOWEST\n";
                std::cout << "3 - BELOW_NORMAL\n";
                std::cout << "4 - NORMAL\n";
                std::cout << "5 - ABOVE_NORMAL\n";
                std::cout << "6 - HIGHEST\n";
                std::cout << "7 - TIME_CRITICAL\n";
                std::cout << "Ваш выбор (1-7): ";

                char prioChoice = _getch();
                std::cout << prioChoice << "\n";

                int prio;
                switch (prioChoice) {
                case '1': prio = THREAD_PRIORITY_IDLE; break;
                case '2': prio = THREAD_PRIORITY_LOWEST; break;
                case '3': prio = THREAD_PRIORITY_BELOW_NORMAL; break;
                case '4': prio = THREAD_PRIORITY_NORMAL; break;
                case '5': prio = THREAD_PRIORITY_ABOVE_NORMAL; break;
                case '6': prio = THREAD_PRIORITY_HIGHEST; break;
                case '7': prio = THREAD_PRIORITY_TIME_CRITICAL; break;
                default:
                    std::cout << "Неверный выбор.\n";
                    Sleep(1000);
                    continue;
                }
                SetThreadPriority(hThreads[threadIndex], prio);
            }
            else if (key == '4') {
                if (stressRunning) {
                    g_exit = true;
                    if (WaitForSingleObject(hStressThread, 2000) == WAIT_TIMEOUT) {
                        TerminateThread(hStressThread, 0);
                    }
                    CloseHandle(hStressThread);
                    g_exit = false;
                    stressRunning = false;
                }
                else {
                    hStressThread = CreateThread(nullptr, 0, StressThread, nullptr, 0, nullptr);
                    if (hStressThread) {
                        stressRunning = true;
                    }
                    else {
                        std::cout << "Не удалось запустить Нагрузчик!\n";
                        Sleep(1000);
                    }
                }
            }
        }

        Sleep(1000);
    }

    g_exit = true;
    if (stressRunning) {
        WaitForSingleObject(hStressThread, 2000);
        CloseHandle(hStressThread);
    }
    WaitForMultipleObjects(3, hThreads, TRUE, 2000);
    for (int i = 0; i < 3; ++i) CloseHandle(hThreads[i]);

    std::cout << "\nПрограмма завершена.\n";
    return 0;
}