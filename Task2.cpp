#include <windows.h>
#include <iostream>
#include <omp.h>
#include<locale>
#include <iomanip>
#include <time.h>

using namespace std;
#define N  100000000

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
int main() {
    SetColor(Green);
    cout << "╔══════════════════════════════════════════════════════════╗" << endl;
    cout << "║     Laboratory Work No. 3. Task 2                        ║" << endl;
    cout << "╚══════════════════════════════════════════════════════════╝" << endl;
    SetColor(Blue);
    cout << "\n Time measurements for different number of threads" << endl;
    cout << "N = 100 000 000"<<endl;
    cout << "Block size = 4315140" << endl;
    
    int num_op = 1;
    int operations[] = {1, 2, 4, 8, 12, 16};
    cout << " ═════════════════════════════════════════════════════════" << endl;
    cout << setw(10) << "Threads" << setw(15) << "Time (sec)" << setw(15) << "Result" << endl;
    cout << " ═════════════════════════════════════════════════════════" << endl;

    for(int i = 0; i<6; i++){
        double start = omp_get_wtime();
        double summ=0.0;
        
        #pragma omp parallel for  reduction(+:summ) schedule(dynamic, 431514*10) num_threads(operations[i])
        for (int j = 0; j< N; j++){
            double x = (j+0.5)/N;
            summ += (4.0/(1.0+x*x))*(1.0/N);
        }
       
        double end = omp_get_wtime();
        double time = end - start;
        SetColor((ConsoleColor)i);
    cout << setw(7) << operations[i] << setw(15) << fixed << setprecision(6) << time << setw(15) << setprecision(8) << summ << endl;
        
}
SetColor(White);
    cout << "Press any key to exit...";
    cin.get();
    return 0;
}