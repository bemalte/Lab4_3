#include <iostream>
#include <thread>
#include <mutex>
#include <array>
#include <chrono>
#include <random>
#include <iomanip>
#include <condition_variable>

using namespace std;
using namespace std::chrono;

class DiningPhilosophers {
private:
    static const int NUM_PHILOSOPHERS = 5;
    array<mutex, NUM_PHILOSOPHERS> forks;   // Вилки как мьютексы
    array<string, NUM_PHILOSOPHERS> states; 
    array<int, NUM_PHILOSOPHERS> meals_eaten;
    array<bool, NUM_PHILOSOPHERS> fork_in_use; // Состояние вилок
    mutex state_mutex;  // Для синхронизации вывода состояния
    mutex eating_mutex; // Для контроля количества одновременно едящих
    int currently_eating = 0; // Текущее количество едящих философов

    // Генераторы случайных чисел для времени размышления и еды
    random_device rd;
    mt19937 gen;
    uniform_int_distribution<> think_time;
    uniform_int_distribution<> eat_time;

public:
    // Инициализация всех структур
    DiningPhilosophers() : gen(rd()), think_time(1000, 3000), eat_time(1000, 2000) {
        for (int i = 0; i < NUM_PHILOSOPHERS; ++i) {
            states[i] = "Thinking";  // Начальное состояние - размышление
            meals_eaten[i] = 0;      
            fork_in_use[i] = false; 
        }
    }

    // Основной цикл жизни философа
    void philosopher(int id) {
        while (true) {  // Бесконечный цикл
            think(id);  // Думает
            eat(id);    // Ест
        }
    }

private:
    // Думает
    void think(int id) {
        {
            lock_guard<mutex> lock(state_mutex); // Блокировка для вывода
            states[id] = "Thinking";
            printState(id);  // Вывод текущего состояния
        }
        this_thread::sleep_for(milliseconds(think_time(gen))); // Случайная задержка
    }

    // Проверка возможности начать есть
    bool canEat(int id) {
        lock_guard<mutex> lock(state_mutex);

        // Определение соседей (левого и правого философов)
        int left = (id + NUM_PHILOSOPHERS - 1) % NUM_PHILOSOPHERS;
        int right = (id + 1) % NUM_PHILOSOPHERS;

        // Проверка условий:
        bool neighbors_eating = (states[left] == "Eating" || states[right] == "Eating");
        bool forks_available = !fork_in_use[id] && !fork_in_use[(id + 1) % NUM_PHILOSOPHERS];

        // Можно есть, если соседи не едят И обе нужные вилки свободны
        return !neighbors_eating && forks_available;
    }

    // Ест
    void eat(int id) {

        {
            lock_guard<mutex> lock(state_mutex);
            states[id] = "Hungry";
            printState(id);
        }

        // Ожидание возможности начать есть
        bool can_start_eating = false;
        while (!can_start_eating) {
            {
                lock_guard<mutex> eating_lock(eating_mutex);
                // Проверка ограничения (максимум 2 философа одновременно)
                if (currently_eating < 2) {
                    if (canEat(id)) {  // Если условия выполнены
                        // Захват вилок
                        fork_in_use[id] = true;  // Левая вилка
                        fork_in_use[(id + 1) % NUM_PHILOSOPHERS] = true;  // Правая вилка
                        currently_eating++;  // Увеличение кол-ва едящих
                        can_start_eating = true;
                    }
                }
            }
            if (!can_start_eating) {
                // Пауза перед повторной проверкой
                this_thread::sleep_for(milliseconds(100));
            }
        }

        // Начало приёма пищи
        {
            lock_guard<mutex> state_lock(state_mutex);
            states[id] = "Eating";
            meals_eaten[id]++;  // Увеличение кол-ва приема пищи
            printState(id);
        }

        // Процесс еды
        this_thread::sleep_for(milliseconds(eat_time(gen)));

        // Завершение приема пищи
        {
            lock_guard<mutex> state_lock(state_mutex);
            states[id] = "Finished eating";
            // Освобождение вилок
            fork_in_use[id] = false;
            fork_in_use[(id + 1) % NUM_PHILOSOPHERS] = false;
            currently_eating--;  // Уменьшение кол-ва едящих
            printState(id);
        }
    }

    // Состояние вилки
    string getForkState(int fork_id) {
        return fork_in_use[fork_id] ? "[-]" : "[+]";  // [-] - занята, [+] - свободна
    }

    // Вилки философа
    string getPhilosopherForks(int id) {
        int left_fork = id;  // Левая вилка имеет тот же ID, что и философ
        int right_fork = (id + 1) % NUM_PHILOSOPHERS;  // Правая вилка
        return "Forks: " + to_string(left_fork) + getForkState(left_fork) +
            ", " + to_string(right_fork) + getForkState(right_fork);
    }

    // Вывод текущего состояния философа
    void printState(int id) {
        static int step = 0;  // Счетчик шагов для наглядности
        cout << "Step " << ++step << ": ";
        cout << "Philosopher " << (id + 1) << ": " << states[id]
            << ", " << getPhilosopherForks(id)
            << ", Meals: " << meals_eaten[id]
            << endl;
        cout.flush();
        this_thread::sleep_for(milliseconds(50));  // Задержка для читаемости вывода
    }
};

int main() {
    DiningPhilosophers dp;  // Создание обедающих философов
    array<thread, 5> philosophers;  // Массив потоков-философов

    // Создание потоков для каждого философа
    for (int i = 0; i < 5; ++i) {
        philosophers[i] = thread(&DiningPhilosophers::philosopher, &dp, i);
    }

    cout << "Press Enter to exit..." << endl;
    cin.get();  // Ожидание нажатия Enter

    // Отсоединение потоков при завершении
    for (auto& p : philosophers) {
        p.detach();
    }

    return 0;
}