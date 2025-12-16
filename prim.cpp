#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <chrono>
#include <random>
#include <atomic>
#include <semaphore>
#include <barrier>
#include <algorithm>
#include <iomanip>
#include <cstring>
#include <condition_variable>
#include <numeric> 

using namespace std;

// Класс для измерения времени
class StopWatch {
private:
    chrono::high_resolution_clock::time_point start_time;

public:
    void Start() {
        start_time = chrono::high_resolution_clock::now();
    }

    long long Stop() {
        auto end_time = chrono::high_resolution_clock::now();
        return chrono::duration_cast<chrono::microseconds>(end_time - start_time).count();
    }
};

// Классы примитивов синхронизации
class SpinLock {
private:
    atomic_flag flag = ATOMIC_FLAG_INIT;

public:
    void lock() {
        while (flag.test_and_set(memory_order_acquire));
    }

    void unlock() {
        flag.clear(memory_order_release);
    }
};

class SpinWait {
private:
    atomic<bool> flag{ false };

public:
    void lock() {
        bool expected = false;
        while (!flag.compare_exchange_weak(expected, true, memory_order_acquire)) {
            expected = false;
            this_thread::yield();
        }
    }

    void unlock() {
        flag.store(false, memory_order_release);
    }
};

class Monitor {
private:
    mutex mtx;
    condition_variable cv;
    bool available = true;

public:
    void lock() {
        unique_lock<mutex> lock(mtx);
        while (!available) {
            cv.wait(lock);
        }
        available = false;
    }

    void unlock() {
        {
            unique_lock<mutex> lock(mtx);
            available = true;
        }
        cv.notify_one();
    }
};

// Глобальные переменные для тестирования
const int NUM_THREADS = 4;

// Функция для получения случайного символа ASCII (видимые символы)
char getRandomChar() {
    static thread_local random_device rd;
    static thread_local mt19937 gen(rd());
    // Используем видимые символы ASCII от 33 до 126
    uniform_int_distribution<> dis(33, 126);
    return static_cast<char>(dis(gen));
}

// Тесты - КАЖДЫЙ ПОТОК ГЕНЕРИРУЕТ ТОЛЬКО 1 СИМВОЛ
void TestMutex(int id, vector<char>& results, mutex& mtx, StopWatch& timer, long long& total_time,
    char& thread_char) {
    timer.Start();

    // Генерируем символ
    char c = getRandomChar();
    thread_char = c;

    // Синхронизируем доступ к общему результату
    mtx.lock();
    results.push_back(c);
    this_thread::sleep_for(chrono::microseconds(100)); // Небольшая задержка для имитации работы
    mtx.unlock();

    total_time = timer.Stop();
}

void TestSemaphore(int id, vector<char>& results, counting_semaphore<>& sem, StopWatch& timer,
    long long& total_time, char& thread_char) {
    timer.Start();

    // Генерируем символ
    char c = getRandomChar();
    thread_char = c;

    // Синхронизируем доступ к общему результату
    sem.acquire();
    results.push_back(c);
    this_thread::sleep_for(chrono::microseconds(100));
    sem.release();

    total_time = timer.Stop();
}

void TestBarrier(int id, vector<char>& results, barrier<>& bar, StopWatch& timer,
    long long& total_time, char& thread_char) {
    timer.Start();

    // Генерируем символ
    char c = getRandomChar();
    thread_char = c;

    // Добавляем символ в общий результат
    results.push_back(c);
    this_thread::sleep_for(chrono::microseconds(100));

    // Синхронизируем потоки на барьере
    bar.arrive_and_wait();

    total_time = timer.Stop();
}

void TestSpinLock(int id, vector<char>& results, SpinLock& spinlock, StopWatch& timer,
    long long& total_time, char& thread_char) {
    timer.Start();

    // Генерируем символ
    char c = getRandomChar();
    thread_char = c;

    // Синхронизируем доступ к общему результату
    spinlock.lock();
    results.push_back(c);
    this_thread::sleep_for(chrono::microseconds(100));
    spinlock.unlock();

    total_time = timer.Stop();
}

void TestSpinWait(int id, vector<char>& results, SpinWait& spwait, StopWatch& timer,
    long long& total_time, char& thread_char) {
    timer.Start();

    // Генерируем символ
    char c = getRandomChar();
    thread_char = c;

    // Синхронизируем доступ к общему результату
    spwait.lock();
    results.push_back(c);
    this_thread::sleep_for(chrono::microseconds(100));
    spwait.unlock();

    total_time = timer.Stop();
}

void TestMonitor(int id, vector<char>& results, Monitor& mon, StopWatch& timer,
    long long& total_time, char& thread_char) {
    timer.Start();

    // Генерируем символ
    char c = getRandomChar();
    thread_char = c;

    // Синхронизируем доступ к общему результату
    mon.lock();
    results.push_back(c);
    this_thread::sleep_for(chrono::microseconds(100));
    mon.unlock();

    total_time = timer.Stop();
}

// Функция для отображения символов
void displayChars(const vector<char>& chars, const string& label) {
    cout << label << ": ";

    for (size_t i = 0; i < chars.size(); ++i) {
        cout << "'" << chars[i] << "' (код: " << static_cast<int>(chars[i]) << ")";
        if (i < chars.size() - 1) {
            cout << ", ";
        }
    }
    cout << endl;
}

// Функция для отображения символов по потокам
void displayThreadChars(const vector<char>& thread_chars, const string& label) {
    cout << label << ":" << endl;
    for (size_t i = 0; i < thread_chars.size(); ++i) {
        cout << "  Поток " << i+1 << ": символ '" << thread_chars[i]
            << "' (код: " << static_cast<int>(thread_chars[i]) << ")" << endl;
    }
}

// Функция для вычисления среднего значения
double calculateAverage(const vector<long long>& times) {
    if (times.empty()) return 0.0;
    long long sum = accumulate(times.begin(), times.end(), 0LL);
    return static_cast<double>(sum) / times.size();
}

int main() {

    // Векторы для хранения средних времен каждого теста
    vector<double> average_times;
    vector<string> test_names = { "Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor" };

    // Тест 1: Mutex
    {
        cout << "\nТЕСТ 1: MUTEX" << endl;

        vector<char> global_results;
        vector<thread> threads;
        vector<long long> thread_times(NUM_THREADS, 0);
        vector<char> thread_chars(NUM_THREADS);
        mutex mtx;
        StopWatch global_timer;

        global_timer.Start();
        for (int i = 0; i < NUM_THREADS; ++i) {
            threads.emplace_back(TestMutex, i, ref(global_results), ref(mtx),
                ref(global_timer), ref(thread_times[i]), ref(thread_chars[i]));
        }

        for (auto& t : threads) {
            t.join();
        }
        long long global_time = global_timer.Stop();

        // Вывод результатов
        displayThreadChars(thread_chars, "Сгенерированные символы по потокам");

        cout << "\nВремя выполнения каждого потока:" << endl;
        long long total_thread_time = 0;
        for (int i = 0; i < NUM_THREADS; ++i) {
            cout << "Поток " << i+1 << ": " << thread_times[i] << " мкс" << endl;
            total_thread_time += thread_times[i];
        }

        // Вычисление и вывод среднего времени
        double avg_time = calculateAverage(thread_times);
        average_times.push_back(avg_time);

        cout << "Среднее время потока: " << fixed << setprecision(2) << avg_time << " мкс" << endl;

    }

    // Тест 2: Semaphore
    {
        cout << "\nТЕСТ 2: SEMAPHORE" << endl;


        vector<char> global_results;
        vector<thread> threads;
        vector<long long> thread_times(NUM_THREADS, 0);
        vector<char> thread_chars(NUM_THREADS);
        counting_semaphore<> sem(1);
        StopWatch global_timer;

        global_timer.Start();
        for (int i = 0; i < NUM_THREADS; ++i) {
            threads.emplace_back(TestSemaphore, i, ref(global_results), ref(sem),
                ref(global_timer), ref(thread_times[i]), ref(thread_chars[i]));
        }

        for (auto& t : threads) {
            t.join();
        }
        long long global_time = global_timer.Stop();

        // Вывод результатов
        displayThreadChars(thread_chars, "Сгенерированные символы по потокам");

        cout << "\nВремя выполнения каждого потока:" << endl;
        long long total_thread_time = 0;
        for (int i = 0; i < NUM_THREADS; ++i) {
            cout << "Поток " << i+1 << ": " << thread_times[i] << " мкс" << endl;
            total_thread_time += thread_times[i];
        }

        // Вычисление и вывод среднего времени
        double avg_time = calculateAverage(thread_times);
        average_times.push_back(avg_time);

        cout << "Среднее время потока: " << fixed << setprecision(2) << avg_time << " мкс" << endl;

    }

    // Тест 3: Barrier
    {
        cout << "\nТЕСТ 3: BARRIER" << endl;

        vector<char> global_results;
        vector<thread> threads;
        vector<long long> thread_times(NUM_THREADS, 0);
        vector<char> thread_chars(NUM_THREADS);
        barrier<> bar(NUM_THREADS);
        StopWatch global_timer;

        global_timer.Start();
        for (int i = 0; i < NUM_THREADS; ++i) {
            threads.emplace_back(TestBarrier, i, ref(global_results), ref(bar),
                ref(global_timer), ref(thread_times[i]), ref(thread_chars[i]));
        }

        for (auto& t : threads) {
            t.join();
        }
        long long global_time = global_timer.Stop();

        // Вывод результатов
        displayThreadChars(thread_chars, "Сгенерированные символы по потокам");

        cout << "\nВремя выполнения каждого потока:" << endl;
        long long total_thread_time = 0;
        for (int i = 0; i < NUM_THREADS; ++i) {
            cout << "Поток " << i+1 << ": " << thread_times[i] << " мкс" << endl;
            total_thread_time += thread_times[i];
        }

        // Вычисление и вывод среднего времени
        double avg_time = calculateAverage(thread_times);
        average_times.push_back(avg_time);

        cout << "Среднее время потока: " << fixed << setprecision(2) << avg_time << " мкс" << endl;

    }

    // Тест 4: SpinLock
    {
        cout << "\nТЕСТ 4: SPINLOCK" << endl;

        vector<char> global_results;
        vector<thread> threads;
        vector<long long> thread_times(NUM_THREADS, 0);
        vector<char> thread_chars(NUM_THREADS);
        SpinLock spinlock;
        StopWatch global_timer;

        global_timer.Start();
        for (int i = 0; i < NUM_THREADS; ++i) {
            threads.emplace_back(TestSpinLock, i, ref(global_results), ref(spinlock),
                ref(global_timer), ref(thread_times[i]), ref(thread_chars[i]));
        }

        for (auto& t : threads) {
            t.join();
        }
        long long global_time = global_timer.Stop();

        // Вывод результатов
        displayThreadChars(thread_chars, "Сгенерированные символы по потокам");

        cout << "\nВремя выполнения каждого потока:" << endl;
        long long total_thread_time = 0;
        for (int i = 0; i < NUM_THREADS; ++i) {
            cout << "Поток " << i+1 << ": " << thread_times[i] << " мкс" << endl;
            total_thread_time += thread_times[i];
        }

        // Вычисление и вывод среднего времени
        double avg_time = calculateAverage(thread_times);
        average_times.push_back(avg_time);

        cout << "Среднее время потока: " << fixed << setprecision(2) << avg_time << " мкс" << endl;

    }

    // Тест 5: SpinWait
    {
        cout << "\nТЕСТ 5: SPINWAIT" << endl;


        vector<char> global_results;
        vector<thread> threads;
        vector<long long> thread_times(NUM_THREADS, 0);
        vector<char> thread_chars(NUM_THREADS);
        SpinWait spwait;
        StopWatch global_timer;

        global_timer.Start();
        for (int i = 0; i < NUM_THREADS; ++i) {
            threads.emplace_back(TestSpinWait, i, ref(global_results), ref(spwait),
                ref(global_timer), ref(thread_times[i]), ref(thread_chars[i]));
        }

        for (auto& t : threads) {
            t.join();
        }
        long long global_time = global_timer.Stop();

        // Вывод результатов
        displayThreadChars(thread_chars, "Сгенерированные символы по потокам");

        cout << "\nВремя выполнения каждого потока:" << endl;
        long long total_thread_time = 0;
        for (int i = 0; i < NUM_THREADS; ++i) {
            cout << "Поток " << i+1 << ": " << thread_times[i] << " мкс" << endl;
            total_thread_time += thread_times[i];
        }

        // Вычисление и вывод среднего времени
        double avg_time = calculateAverage(thread_times);
        average_times.push_back(avg_time);

        cout << "Среднее время потока: " << fixed << setprecision(2) << avg_time << " мкс" << endl;

    }

    // Тест 6: Monitor
    {
        cout << "\nТЕСТ 6: MONITOR" << endl;


        vector<char> global_results;
        vector<thread> threads;
        vector<long long> thread_times(NUM_THREADS, 0);
        vector<char> thread_chars(NUM_THREADS);
        Monitor mon;
        StopWatch global_timer;

        global_timer.Start();
        for (int i = 0; i < NUM_THREADS; ++i) {
            threads.emplace_back(TestMonitor, i, ref(global_results), ref(mon),
                ref(global_timer), ref(thread_times[i]), ref(thread_chars[i]));
        }

        for (auto& t : threads) {
            t.join();
        }
        long long global_time = global_timer.Stop();

        // Вывод результатов
        displayThreadChars(thread_chars, "Сгенерированные символы по потокам");

        cout << "\nВремя выполнения каждого потока:" << endl;
        long long total_thread_time = 0;
        for (int i = 0; i < NUM_THREADS; ++i) {
            cout << "Поток " << i+1 << ": " << thread_times[i] << " мкс" << endl;
            total_thread_time += thread_times[i];
        }

        // Вычисление и вывод среднего времени
        double avg_time = calculateAverage(thread_times);
        average_times.push_back(avg_time);

        cout << "Среднее время потока: " << fixed << setprecision(2) << avg_time << " мкс" << endl;

    }


    cout << left << setw(15) << "\nПримитив" << " | " << "Среднее время потока (мкс)" << endl;
    

    for (size_t i = 0; i < test_names.size(); ++i) {
        cout << left << setw(15) << test_names[i] << " | "
            << fixed << setprecision(2) << average_times[i] << " мкс" << endl;
    }

    // Нахождение самого быстрого и самого медленного примитива
    auto min_it = min_element(average_times.begin(), average_times.end());
    auto max_it = max_element(average_times.begin(), average_times.end());

    size_t min_index = distance(average_times.begin(), min_it);
    size_t max_index = distance(average_times.begin(), max_it);

    cout << "\nАНАЛИЗ ПРОИЗВОДИТЕЛЬНОСТИ:\n" << endl;
    
    cout << "Самый быстрый примитив: " << test_names[min_index]
        << " (" << average_times[min_index] << " мкс)" << endl;
    cout << "Самый медленный примитив: " << test_names[max_index]
        << " (" << average_times[max_index] << " мкс)" << endl;

    return 0;
}