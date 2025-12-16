#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <limits>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <future>

using namespace std;

// Данные о работниках
struct Employee {
    string full_name;
    string position;
    int age;
    double salary;
};

// Очистка буфера ввода
void clearInputBuffer() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// Генерация случайной зарплаты
double generateRandomSalary() {
    // Зарплата от 30000 до 150000 рублей
    return 30000 + (rand() % 120001);  // Целое число
}

// Форматирование ФИО
string formatFullName(const string& surname, const string& name, const string& patronymic) {
    if (name.empty() || patronymic.empty()) return surname;
    return surname + " " + name[0] + ". " + patronymic[0] + ".";
}

// Генерация тестовых данных
vector<Employee> generateTestData(int size) {
    vector<Employee> employees;
    employees.reserve(size);

    vector<string> surnames = { "Иванов", "Петров", "Сидоров", "Козлов", "Смирнов",
                               "Васильев", "Николаев", "Александров", "Дмитриев", "Андреев" };
    vector<string> names = { "Иван", "Петр", "Алексей", "Дмитрий", "Сергей",
                            "Андрей", "Николай", "Александр", "Михаил", "Владимир" };
    vector<string> patronymics = { "Иванович", "Петрович", "Алексеевич", "Дмитриевич",
                                  "Сергеевич", "Андреевич", "Николаевич", "Александрович",
                                  "Михайлович", "Владимирович" };
    vector<string> positions = { "Д", "А", "Б", "В", "Г" };

    for (int i = 0; i < size; i++) {
        Employee emp;
        string surname = surnames[rand() % surnames.size()];
        string name = names[rand() % names.size()];
        string patronymic = patronymics[rand() % patronymics.size()];

        emp.full_name = formatFullName(surname, name, patronymic);
        emp.position = positions[rand() % positions.size()];
        emp.age = 20 + rand() % 40; // Возраст от 20 до 60 лет
        emp.salary = generateRandomSalary();

        employees.push_back(emp);
    }

    return employees;
}

// Функция для ручного ввода сотрудников
vector<Employee> inputEmployeesManually(int count) {
    vector<Employee> employees;
    employees.reserve(count);

    cout << "\n Ручной ввод данных о сотрудниках \n";

    for (int i = 0; i < count; i++) {
        Employee emp;
        string surname, name, patronymic;

        cout << "\n--- Сотрудник " << i + 1 << " ---\n";

        cout << "Фамилия: ";
        cin >> surname;
        cout << "Имя: ";
        cin >> name;
        cout << "Отчество: ";
        cin >> patronymic;

        emp.full_name = formatFullName(surname, name, patronymic);

        cout << "Должность: ";
        cin >> emp.position;

        cout << "Возраст: ";
        while (!(cin >> emp.age) || emp.age < 18 || emp.age > 100) {
            cout << "Ошибка! Введите корректный возраст (18-100): ";
            clearInputBuffer();
        }

        char salary_choice;
        cout << "Сгенерировать зарплату автоматически? (y/n): ";
        cin >> salary_choice;
        clearInputBuffer();

        if (salary_choice == 'y' || salary_choice == 'Y') {
            emp.salary = generateRandomSalary();
            cout << "Сгенерированная зарплата: " << fixed << setprecision(0) << emp.salary << " руб.\n";
        }
        else {
            cout << "Введите зарплата (целое число): ";
            while (!(cin >> emp.salary) || emp.salary < 0) {
                cout << "Ошибка! Введите корректную зарплату: ";
                clearInputBuffer();
            }
        }

        employees.push_back(emp);
        clearInputBuffer(); // Очищаем буфер после ввода
    }

    return employees;
}

// Добавление одного сотрудника
void addEmployee(vector<Employee>& employees) {
    Employee emp;
    string surname, name, patronymic;

    cout << "\n Добавление нового сотрудника \n";

    cout << "Фамилия: ";
    cin >> surname;
    cout << "Имя: ";
    cin >> name;
    cout << "Отчество: ";
    cin >> patronymic;

    emp.full_name = formatFullName(surname, name, patronymic);

    cout << "Должность: ";
    cin >> emp.position;

    cout << "Возраст: ";
    while (!(cin >> emp.age) || emp.age < 18 || emp.age > 100) {
        cout << "Ошибка! Введите корректный возраст (18-100): ";
        clearInputBuffer();
    }

    char salary_choice;
    cout << "Сгенерировать зарплату автоматически? (y/n): ";
    cin >> salary_choice;
    clearInputBuffer();

    if (salary_choice == 'y' || salary_choice == 'Y') {
        emp.salary = generateRandomSalary();
        cout << "Сгенерированная зарплата: " << fixed << setprecision(0) << emp.salary << " руб.\n";
    }
    else {
        cout << "Введите зарплату (целое число): ";
        while (!(cin >> emp.salary) || emp.salary < 0) {
            cout << "Ошибка! Введите корректную зарплату: ";
            clearInputBuffer();
        }
    }

    employees.push_back(emp);
    cout << "Сотрудник успешно добавлен!\n";
    clearInputBuffer(); // Очищаем буфер после ввода
}

// Функция обработки данных (однопоточная версия)
void processSingleThread(const vector<Employee>& employees, int& avg_age, double& max_salary) {
    int count = 0;
    int total_age = 0;
    max_salary = 0.0;

    // Первый проход: подсчет среднего возраста для должности "Д"
    for (const auto& emp : employees) {
        if (emp.position == "Д") {
            count++;
            total_age += emp.age;
        }
    }

    if (count > 0) {
        avg_age = total_age / count; // Целочисленное деление для округления

        // Второй проход: поиск максимальной зарплаты
        for (const auto& emp : employees) {
            if (emp.position == "Д" && abs(emp.age - avg_age) <= 2) {
                if (emp.salary > max_salary) {
                    max_salary = emp.salary;
                }
            }
        }
    }
    else {
        avg_age = 0;
        max_salary = 0.0;
    }
}

// Структура для хранения промежуточных результатов
struct ThreadResult {
    int count = 0;
    int total_age = 0;
    double max_salary = 0.0;
};

// Оптимизированная функция для обработки части данных в потоке
void processChunk(const vector<Employee>& employees, int start, int end,
    int global_avg_age, bool first_phase, ThreadResult& result) {
    int local_count = 0;
    int local_total_age = 0;
    double local_max_salary = 0.0;

    if (first_phase) {
        // Первая фаза: только подсчет
        for (int i = start; i < end; i++) {
            if (employees[i].position == "Д") {
                local_count++;
                local_total_age += employees[i].age;
            }
        }
    }
    else {
        // Вторая фаза: поиск с использованием известного среднего возраста
        for (int i = start; i < end; i++) {
            if (employees[i].position == "Д" && abs(employees[i].age - global_avg_age) <= 2) {
                if (employees[i].salary > local_max_salary) {
                    local_max_salary = employees[i].salary;
                }
            }
        }
    }

    result.count = local_count;
    result.total_age = local_total_age;
    result.max_salary = local_max_salary;
}

// Обработка данных (многопоточная версия)
void processMultiThread(const vector<Employee>& employees, int num_threads,
    int& avg_age, double& max_salary) {
    if (employees.empty() || num_threads <= 0) {
        avg_age = 0;
        max_salary = 0.0;
        return;
    }

    // Настройка числа потоков для небольших данных
    int actual_threads = num_threads;
    size_t data_size = employees.size();

    // Если данных мало, используем меньше потоков
    if (data_size < 1000) {
        actual_threads = min(num_threads, 2);
    }
    if (data_size < 100) {
        actual_threads = 1; // Мало данных - используем однопоточный режим
        processSingleThread(employees, avg_age, max_salary);
        return;
    }

    // Первый этап: подсчет среднего возраста (параллельно)
    vector<future<ThreadResult>> futures;
    int chunk_size = data_size / actual_threads;

    // Запуск потоков для первого этапа
    for (int i = 0; i < actual_threads; i++) {
        int start = i * chunk_size;
        int end = (i == actual_threads - 1) ? data_size : start + chunk_size;

        futures.push_back(async(launch::async, [&employees, start, end]() {
            ThreadResult result;
            processChunk(employees, start, end, 0, true, result);
            return result;
            }));
    }

    // Сбор результатов первого этапа
    int total_count = 0;
    int total_age = 0;
    for (auto& future : futures) {
        ThreadResult result = future.get();
        total_count += result.count;
        total_age += result.total_age;
    }

    // Расчет среднего возраста
    if (total_count > 0) {
        avg_age = total_age / total_count;
    }
    else {
        avg_age = 0;
        max_salary = 0.0;
        return;
    }

    // Второй этап: поиск максимальной зарплаты (параллельно)
    futures.clear();

    // Запуск потоков для второго этапа
    for (int i = 0; i < actual_threads; i++) {
        int start = i * chunk_size;
        int end = (i == actual_threads - 1) ? data_size : start + chunk_size;

        futures.push_back(async(launch::async, [&employees, start, end, avg_age]() {
            ThreadResult result;
            processChunk(employees, start, end, avg_age, false, result);
            return result;
            }));
    }

    // Сбор результатов второго этапа
    max_salary = 0.0;
    for (auto& future : futures) {
        ThreadResult result = future.get();
        if (result.max_salary > max_salary) {
            max_salary = result.max_salary;
        }
    }
}

// Вывод информации о сотрудниках
void printEmployees(const vector<Employee>& employees, int limit = 10) {
    cout << "\nСписок сотрудников (" << employees.size() << " человек):\n";
    cout << "\n";
    cout << left << setw(25) << "ФИО"
        << setw(15) << "Должность"
        << setw(10) << "Возраст"
        << setw(15) << "Зарплата (руб.)" << endl;
    cout << "\n";

    int display_count = min(limit, (int)employees.size());
    for (int i = 0; i < display_count; i++) {
        const auto& emp = employees[i];
        cout << left << setw(25) << emp.full_name
            << setw(15) << emp.position
            << setw(10) << emp.age
            << fixed << setprecision(0) << setw(15) << emp.salary << endl;
    }

    if (employees.size() > display_count) {
        cout << "... и еще " << employees.size() - display_count << " сотрудников\n";
    }
    cout << "\n";
}

// Вывод сотрудников с должностью 'Д' (только первые 10)
void printEmployeesWithPositionD(const vector<Employee>& employees, int limit = 10) {
    int count_D = 0;

    // Сначала считаем, сколько всего сотрудников с должностью 'Д'
    for (const auto& emp : employees) {
        if (emp.position == "Д") {
            count_D++;
        }
    }

    cout << "\nСотрудники с должностью 'Д' (" << count_D << " человек):\n";
    cout << "\n";
    cout << left << setw(25) << "ФИО"
        << setw(10) << "Возраст"
        << setw(15) << "Зарплата (руб.)" << endl;
    cout << "\n";

    if (count_D == 0) {
        cout << "Сотрудников с должностью 'Д' не найдено!\n\n";
        return;
    }

    int displayed = 0;
    for (const auto& emp : employees) {
        if (emp.position == "Д") {
            cout << left << setw(25) << emp.full_name
                << setw(10) << emp.age
                << fixed << setprecision(0) << setw(15) << emp.salary << endl;

            displayed++;
            if (displayed >= limit) {
                break;
            }
        }
    }

    if (count_D > displayed) {
        cout << "... и еще " << count_D - displayed << " сотрудников с должностью 'Д'\n";
    }
    cout << "\n";
}

// Меню программы
void displayMenu() {
    cout << "\n=== МЕНЮ ===\n";
    cout << "1. Добавить нового сотрудника\n";
    cout << "2. Показать всех сотрудников\n";
    cout << "3. Выполнить однопоточную обработку\n";
    cout << "4. Выполнить многопоточную обработку\n";
    cout << "5. Сравнить оба метода\n";
    cout << "6. Статистика по должности 'Д'\n";
    cout << "7. Выход\n";
    cout << "Выберите действие (1-7): ";
}

int main() {
    
    setlocale(LC_ALL, "ru_RU.UTF-8");
    srand(static_cast<unsigned int>(time(nullptr)));

    vector<Employee> employees;
    int data_size;
    int num_threads;

    cout << "Программа многопоточной обработки данных о сотрудниках \n";

    // Начальная инициализация
    cout << "\nВведите начальное количество сотрудников: ";
    while (!(cin >> data_size) || data_size <= 0) {
        cout << "Ошибка! Введите положительное число: ";
        clearInputBuffer();
    }

    cout << "Выберите способ создания данных:\n";
    cout << "1. Сгенерировать автоматически\n";
    cout << "2. Ввести вручную\n";
    cout << "Выбор (1-2): ";

    int choice;
    while (!(cin >> choice) || (choice != 1 && choice != 2)) {
        cout << "Ошибка! Введите 1 или 2: ";
        clearInputBuffer();
    }

    if (choice == 1) {
        employees = generateTestData(data_size);
        cout << "\nСгенерировано " << data_size << " тестовых записей.\n";
    }
    else {
        employees = inputEmployeesManually(data_size);
    }

    cout << "\nВведите количество потоков для многопоточных операций: ";
    while (!(cin >> num_threads) || num_threads <= 0) {
        cout << "Ошибка! Введите положительное число: ";
        clearInputBuffer();
    }

    
    unsigned int hardware_threads = thread::hardware_concurrency();
    if (hardware_threads == 0) {
        hardware_threads = 2; // Значение по умолчанию
    }
    cout << "Доступно аппаратных потоков: " << hardware_threads << endl;

    // Основной цикл программы
    int menu_choice;
    do {
        displayMenu();
        while (!(cin >> menu_choice) || menu_choice < 1 || menu_choice > 7) {
            cout << "Ошибка! Введите число от 1 до 7: ";
            clearInputBuffer();
        }

        switch (menu_choice) {
        case 1: {
            // Добавление нового сотрудника
            addEmployee(employees);
            break;
        }

        case 2: {
            // Показать всех сотрудников
            printEmployees(employees);
            break;
        }

        case 3: {
            // Однопоточная обработка
            cout << "\n    Однопоточная обработка \n";
            int avg_age;
            double max_salary;

            auto start_time = chrono::high_resolution_clock::now();
            processSingleThread(employees, avg_age, max_salary);
            auto end_time = chrono::high_resolution_clock::now();

            auto duration = chrono::duration_cast<chrono::microseconds>(end_time - start_time);

            cout << "Время выполнения: " << duration.count() << " микросекунд ("
                << duration.count() / 1000.0 << " мс)\n";

            if (avg_age > 0) {
                cout << "Средний возраст для должности 'Д': " << avg_age << " лет\n";
                cout << "Наибольшая зарплата (возраст +-2 года от среднего): "
                    << fixed << setprecision(0) << max_salary << " руб.\n";
            }
            else {
                cout << "Сотрудников с должностью 'Д' не найдено!\n";
            }
            break;
        }

        case 4: {
            // Многопоточная обработка
            cout << "\nМногопоточная обработка (" << num_threads << " потоков) \n";
            int avg_age;
            double max_salary;

            auto start_time = chrono::high_resolution_clock::now();
            processMultiThread(employees, num_threads, avg_age, max_salary);
            auto end_time = chrono::high_resolution_clock::now();

            auto duration = chrono::duration_cast<chrono::microseconds>(end_time - start_time);

            cout << "Время выполнения: " << duration.count() << " микросекунд ("
                << duration.count() / 1000.0 << " мс)\n";

            if (avg_age > 0) {
                cout << "Средний возраст для должности 'Д': " << avg_age << " лет\n";
                cout << "Наибольшая зарплата (возраст +-2 года от среднего): "
                    << fixed << setprecision(0) << max_salary << " руб.\n";
            }
            else {
                cout << "Сотрудников с должностью 'Д' не найдено!\n";
            }
            break;
        }

        case 5: {
            // Сравнение методов
            cout << "\n    Сравнение методов обработки    \n";
            cout << "Размер данных: " << employees.size() << " сотрудников\n";
            cout << "Количество потоков: " << num_threads << endl;

            // Однопоточная
            int avg_age_single;
            double max_salary_single;
            auto start_single = chrono::high_resolution_clock::now();
            processSingleThread(employees, avg_age_single, max_salary_single);
            auto end_single = chrono::high_resolution_clock::now();
            auto duration_single = chrono::duration_cast<chrono::microseconds>(end_single - start_single);

            // Многопоточная
            int avg_age_multi;
            double max_salary_multi;
            auto start_multi = chrono::high_resolution_clock::now();
            processMultiThread(employees, num_threads, avg_age_multi, max_salary_multi);
            auto end_multi = chrono::high_resolution_clock::now();
            auto duration_multi = chrono::duration_cast<chrono::microseconds>(end_multi - start_multi);

            // Вывод результатов
            cout << "\n" << string(60, '-') << "\n";
            cout << left << setw(30) << "Метод обработки"
                << setw(15) << "Время (мкс)"
                << setw(15) << "Время (мс)" << endl;
            cout << string(60, '-') << "\n";

            cout << left << setw(30) << "1. Однопоточный"
                << setw(15) << duration_single.count()
                << setw(15) << fixed << setprecision(3) << duration_single.count() / 1000.0 << endl;

            cout << left << setw(30) << "2. Многопоточный"
                << setw(15) << duration_multi.count()
                << setw(15) << fixed << setprecision(3) << duration_multi.count() / 1000.0 << endl;
            cout << string(60, '-') << "\n";

            // Проверка корректности
            if (avg_age_single == avg_age_multi &&
                abs(max_salary_single - max_salary_multi) < 1.0) {
                cout << "Результаты обоих методов совпадают:\n";
                cout << "  Средний возраст: " << avg_age_single << " лет\n";
                cout << "  Макс. зарплата: " << fixed << setprecision(0) << max_salary_single << " руб.\n";
            }
            else {
                cout << "Результаты различаются!\n";
                cout << "Однопоточный: возраст=" << avg_age_single << ", зарплата=" << max_salary_single << endl;
                cout << "Многопоточный: возраст=" << avg_age_multi << ", зарплата=" << max_salary_multi << endl;
            }

            // Вывод разницы во времени
            if (duration_single.count() > duration_multi.count()) {
                cout << "Многопоточный метод быстрее на "
                    << duration_single.count() - duration_multi.count()
                    << " мкс ("
                    << fixed << setprecision(1)
                    << (duration_single.count() - duration_multi.count()) / 1000.0
                    << " мс)\n";
            }
            else {
                cout << "Однопоточный метод быстрее на "
                    << duration_multi.count() - duration_single.count()
                    << " мкс ("
                    << fixed << setprecision(1)
                    << (duration_multi.count() - duration_single.count()) / 1000.0
                    << " мс)\n";
            }

            break;
        }

        case 6: {
            // Статистика по должности Д
            cout << "\n    Статистика по должности 'Д'    \n";

            int count_D = 0;
            int total_age_D = 0;
            double total_salary_D = 0.0;
            double min_salary_D = numeric_limits<double>::max();
            double max_salary_D = 0.0;

            for (const auto& emp : employees) {
                if (emp.position == "Д") {
                    count_D++;
                    total_age_D += emp.age;
                    total_salary_D += emp.salary;

                    if (emp.salary < min_salary_D) min_salary_D = emp.salary;
                    if (emp.salary > max_salary_D) max_salary_D = emp.salary;
                }
            }

            cout << "Всего сотрудников в базе: " << employees.size() << "\n";
            cout << "Сотрудников с должностью 'Д': " << count_D << "\n";

            if (count_D > 0) {
                int avg_age = total_age_D / count_D; // Округление до целого
                double avg_salary = total_salary_D / count_D;

                cout << "Процент сотрудников с должностью 'Д': "
                    << fixed << setprecision(2) << (count_D * 100.0 / employees.size()) << "%\n";
                cout << "Средний возраст: " << avg_age << " лет\n";
                cout << "Средняя зарплата: " << fixed << setprecision(0) << avg_salary << " руб.\n";
                cout << "Минимальная зарплата: " << fixed << setprecision(0) << min_salary_D << " руб.\n";
                cout << "Максимальная зарплата: " << fixed << setprecision(0) << max_salary_D << " руб.\n";

                // Вывод только первых 10 сотрудников с должностью 'Д'
                printEmployeesWithPositionD(employees, 10);
            }
            else {
                cout << "Сотрудников с должностью 'Д' не найдено!\n";
            }
            break;
        }

        case 7: {
            cout << "\nВыход из программы...\n";
            break;
        }
        }

        clearInputBuffer(); // Очищаем буфер после каждого выбора меню
    } while (menu_choice != 7);

    return 0;
}