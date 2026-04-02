#include <windows.h>
#include <iostream>
#include <queue>
#include <cmath>
#include <chrono>
#include <iomanip>
#include <sstream>
using namespace std;

#define THREAD_NUM 12

queue<int> tasks;
bool running = true;
const int N = 100000000;
const int block_size = 431514 * 10;
const int block_count = N / block_size + 1;
int finished_blocks = 0;
double global_sum = 0.0;  
bool all_tasks_completed = false;
CRITICAL_SECTION cs, print_cs;

bool demo = false;

enum ConsoleColor {  
    Black       = 0,
    Blue        = 1,
    Green       = 2,
    Cyan        = 3,   
    Red         = 4,
    Magenta     = 5,   
    Yellow      = 6,  
    White       = 7
};

void SetColor(ConsoleColor text, ConsoleColor background = Black) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, (WORD)((background << 4) | text));
}

void SafePrint(const string& msg, ConsoleColor color = White) {
    EnterCriticalSection(&print_cs);
    SetColor(color);
    cout << msg << endl;
    SetColor(White);
    LeaveCriticalSection(&print_cs);
}

DWORD WINAPI ThreadFunc(LPVOID lpParam) {
    int threadId = (int)lpParam;
    const double h = 1.0 / N; 
    
    while (true) {
        int task = -1;

        EnterCriticalSection(&cs);
        if (!tasks.empty()) {
            task = tasks.front();
            tasks.pop();
        }
        LeaveCriticalSection(&cs);
        
        if (task == -1) {
            if (all_tasks_completed) break;
            SuspendThread(GetCurrentThread());
            continue;
        }
        
        int start = task * block_size;
        int end = (task == (block_count - 1)) ? N : (task + 1) * block_size;
        double summ = 0.0;  
        
        for (int i = start; i < end; i++) {
            double x = (i + 0.5) * h; 
            summ += (4.0 / (1.0 + x * x)) * h;
        }
        
        EnterCriticalSection(&cs);
        global_sum += summ;
        finished_blocks++;
        int current_finished = finished_blocks;
        int current_task = task;
        LeaveCriticalSection(&cs);
        
        if(demo) {
            stringstream ss;
            ss << "Поток " << setw(2) << threadId << " завершил блок " << setw(3) << current_task  << " (выполнено " << setw(2) << current_finished << "/" << block_count << ")";
            SafePrint(ss.str(), Blue);
        }
        
        SuspendThread(GetCurrentThread());
    }
    
    return 0;
}

void demonstration() {
    demo = true;
    
    InitializeCriticalSection(&cs);
    InitializeCriticalSection(&print_cs);
    
    while (!tasks.empty()) tasks.pop();
    for (int k = 0; k < block_count; k++) {
        tasks.push(k);
    }
    
    finished_blocks = 0;
    global_sum = 0.0;
    all_tasks_completed = false;
    
    SetColor(Green);
    cout << "\n╔══════════════════════════════════════════════════════════╗" << endl;
    cout << "║     Вычисление числа π                                   ║" << endl;
    cout << "╚══════════════════════════════════════════════════════════╝" << endl;
    cout << "N = " << N << endl;
    cout << "Размер блока = " << block_size << endl;
    cout << "Количество блоков = " << block_count << endl;
    cout << "Количество потоков = " << THREAD_NUM << endl << endl;
    
    DWORD threadID[THREAD_NUM];
    HANDLE threads[THREAD_NUM];

    for (int i = 0; i < THREAD_NUM; i++) {
        threads[i] = CreateThread(NULL, 0, ThreadFunc, (LPVOID)i, CREATE_SUSPENDED, &threadID[i]);
        if (threads[i] == NULL) {
            cout << "Ошибка создания потока " << i << endl;
            return;
        }
        cout << "Поток " << i << " создан (ID: " << threadID[i] << ")" << endl;
    }
    
    cout << "\n";
    SetColor(Yellow);
    cout << ">>> НАЧАЛО ВЫЧИСЛЕНИЙ <<<" << endl;
    SetColor(White);
    cout << endl;
    
    int blocks_given = 0;
    for (int i = 0; i < THREAD_NUM && blocks_given < block_count; i++) {
        ResumeThread(threads[i]);
        blocks_given++;
        stringstream ss;
        ss << "[ЗАПУСК] Поток " << i << " начал блок " << (blocks_given - 1);
        SafePrint(ss.str(), Green);
        Sleep(5);
    }
    
    while (finished_blocks < block_count) {
        for (int i = 0; i < THREAD_NUM; i++) {
            if (finished_blocks >= block_count) break;
            
            EnterCriticalSection(&cs);
            bool has_tasks = !tasks.empty();
            LeaveCriticalSection(&cs);
            
            if (has_tasks) {
                DWORD suspend_count = ResumeThread(threads[i]);
                if (suspend_count != (DWORD)-1 && suspend_count > 0) {
                    if(demo) {
                        stringstream ss;
                        ss << "[ВОЗОБНОВЛЕНИЕ] Поток " << i << " получает новую задачу";
                        SafePrint(ss.str(), Yellow);
                    }
                    Sleep(2);
                }
            }
        }
        Sleep(1);
    }
    
    cout << endl;
    cout << ">>> ВСЕ БЛОКИ ВЫПОЛНЕНЫ <<<" << endl;
    SetColor(White);
    
    all_tasks_completed = true;
    for (int i = 0; i < THREAD_NUM; i++) {
        ResumeThread(threads[i]);
    }
    
    WaitForMultipleObjects(THREAD_NUM, threads, TRUE, 5000);
    
    for (int i = 0; i < THREAD_NUM; i++) {
        CloseHandle(threads[i]);
    }
    
    DeleteCriticalSection(&cs);
    DeleteCriticalSection(&print_cs);
    
    const double exact_pi = 3.14159265358979323846;
    double error = fabs(global_sum - exact_pi);
    
    cout << "\n";

    cout << fixed << setprecision(15);
    cout << "Вычисленное π: " << global_sum << endl;
    cout << "Точное π:      " << exact_pi << endl;
    cout << "Ошибка:        " << error << endl;
    cout << endl;
}

void time_indicators() {
    demo = false;
    int threads_num[6] = {1, 2, 4, 8, 12, 16};
    SetColor(Green);
    cout << "\n╔══════════════════════════════════════════════════════════╗" << endl;
    cout << "║     Измерение времени для разного количества потоков     ║" << endl;
    cout << "╚══════════════════════════════════════════════════════════╝" << endl;
    cout << "N = " << N << endl;
    cout << "Размер блока = " << block_size << endl;
    cout << "Количество блоков = " << block_count << endl << endl;

     cout << " ═════════════════════════════════════════════════════════" << endl;
    cout << setw(11) << " Количество потоков" << setw(19) << "Время, с" << setw(13) << "π" << endl;
    cout << " ═════════════════════════════════════════════════════════" << endl;
   
    for(int idx = 0; idx < 6; idx++) {
        int num_threads = threads_num[idx];
        
        InitializeCriticalSection(&cs);
        InitializeCriticalSection(&print_cs);
        
        while (!tasks.empty()) tasks.pop();
        for (int k = 0; k < block_count; k++) {
            tasks.push(k);
        }
        
        finished_blocks = 0;
        global_sum = 0.0;
        all_tasks_completed = false;
        
        DWORD threadID[16];
        HANDLE threads[16];
        
        for (int i = 0; i < num_threads; i++) {
            threads[i] = CreateThread(NULL, 0, ThreadFunc, (LPVOID)i, CREATE_SUSPENDED, &threadID[i]);
            if (threads[i] == NULL) {
                cout << "Ошибка создания потока " << i << endl;
                DeleteCriticalSection(&cs);
                DeleteCriticalSection(&print_cs);
                return;
            }
        }
        
        auto start = chrono::high_resolution_clock::now();
        
        int blocks_given = 0;
        for (int i = 0; i < num_threads && blocks_given < block_count; i++) {
            ResumeThread(threads[i]);
            blocks_given++;
        }
        
        while (finished_blocks < block_count) {
            for (int i = 0; i < num_threads; i++) {
                if (finished_blocks >= block_count) break;
                
                EnterCriticalSection(&cs);
                bool has_tasks = !tasks.empty();
                LeaveCriticalSection(&cs);
                
                if (has_tasks) {
                    DWORD suspend_count = ResumeThread(threads[i]);
                    if (suspend_count != (DWORD)-1 && suspend_count > 0) {
                        Sleep(1);
                    }
                }
            }
            Sleep(1);
        }
        
        auto end = chrono::high_resolution_clock::now();
        auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);
        
        all_tasks_completed = true;
        for (int i = 0; i < num_threads; i++) {
            ResumeThread(threads[i]);
        }
        
        WaitForMultipleObjects(num_threads, threads, TRUE, 5000);
        
        for (int i = 0; i < num_threads; i++) {
            CloseHandle(threads[i]);
        }
        
        DeleteCriticalSection(&cs);
        DeleteCriticalSection(&print_cs);
        
        SetColor((ConsoleColor)((idx % 6) + 1));
        cout << setw(7) << num_threads 
             << setw(25) << fixed << setprecision(6) << duration.count() / 1000.0  
             << setw(25) << setprecision(12) << global_sum;         cout << endl;
        SetColor(White);
    }
    cout << endl;
}


int main() {
    SetConsoleOutputCP(CP_UTF8);
    
    cout << "\n";
    SetColor(Green);
    cout << "╔══════════════════════════════════════════════════════════╗" << endl;
    cout << "║     Лабораторная работа №3. Задание 1                    ║" << endl;
    cout << "╚══════════════════════════════════════════════════════════╝" << endl;
    SetColor(White);
    int ans=0;
    while(ans!=3){

        cout << "\nВыберите режим работы:\n";
        
        cout << "  1 - Демонстрация работы\n";
        cout << "  2 - Измерение времени для разного количества потоков\n";
        cout << "  3 - Выход\n";
        cout << "Ваш выбор: ";
        cin >> ans;
            

        
        switch (ans) {
            case 1:
                demonstration();
                
                break;
            case 2:
                time_indicators();
                break;
            case 3:
                cout << "Выход из программы"<<endl;
                break;
            default:
                cout << "Неверный выбор. Запускается демонстрационный режим.\n";
                demonstration();
                break;
        }
    }
    return 0;
}