/*
 * Визуализация сортировок — Qt 5.15
 * Односвязный список
 *
 * Наглядный сценарий:
 *   1. Индексы двигаются (зелёный = i, жёлтый = j)
 *   2. После перемещения — мигание (красные)
 *   3. Затем сравнение / обмен
 *   4. Индекс продолжает движение
 */

#include <QApplication>
#include <QWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QSpinBox>
#include <QSlider>
#include <QPainter>
#include <QPaintEvent>
#include <QRandomGenerator>
#include <algorithm>
#include <vector>
#include <stdlib.h>
#include <time.h>

// ============================================================
struct Node {
    int   value; // Значение, которое хранится в элементе
    Node* next;  // Указатель на следующий элемент
};

// Фазы визуализации одного шага
enum VisPhase {
    PhaseMove,      // индекс(ы) только что переместились
    PhaseBlink,     // мигаем сравниваемые элементы
    PhaseAction     // выполняем сравнение / обмен
};

// ============================================================

//Структура которя описывает текущее состояние шага. Посмотрите на параметры. Можно модифицировать
struct State {
    Node* head;                 // Указатель на первый элемент списка

    int   size;
    int   maxValue;

    int   algo;                 // 0 Bubble, 1 Your Method

    int   genMin;
    int   genMax;
    int   arrayType;

    // Индексы алгоритма
    int   pass;
    Node* iNode;                // внешний индекс  → ЗЕЛЁНЫЙ
    Node* jNode;                // внутренний индекс → ЖЁЛТЫЙ
    Node* minNode;              // для Selection
    int   key;
    bool  innerStarted;
    bool  swapPending;

    // Подсветка сравнения
    Node* comparing1;
    Node* comparing2;

    // Управление фазами
    VisPhase phase;
    int      blinkLeft;         // сколько тиков мигания осталось

    int   comparisons;
    int   swaps;

    bool  running;
    bool  finished;
    int   speedMs;
};


//Состояние объявляем глобальным
State g;

// ============================================================
//                     Для списка
// ============================================================
// Указатель на начало списка находится в структуре State: Node* head;
// Доступ к началу списка осуществляется через g.head. g.head хранит адрес первого элемента односвязного списка.
// buildListFromArray() — функция, которая непосредственно создаёт и связывает элементы списка.

Node* createNode(int value)
{
    Node* n = new Node;
    n->value = value;
    n->next  = nullptr;
    return n;
}

// Подумайте, почему тут двойной указатель. Напришите ответ в комментариях кода
// Двойной указатель нужен, чтобы обнулить исходный g.head после удаления элементов. Если передать обычный указатель, функция изменит только его копию, а сам g.head продолжит указывать на удалённую память.
void clearList(Node** head)
{
    // Пока список не пустой
    while (*head != NULL)
    {
        // Сохраняем адрес первого элемента
        Node* temp = *head;
        // Перемещаем начало списка на следующий элемент
        *head = (*head)->next;
        // Освобождаем память удаляемого элемента
        delete temp;
    }
}
//Создание списка из массива
void buildListFromArray(Node** head, int* mas, int size)
{
    // Очищаем предыдущий список
    clearList(head);
    // Указатель на последний элемент списка
    Node* tail = NULL;
    // Перебираем все элементы массива
    for (int i = 0; i < size; i++)
    {
        // Создаём новый узел со значением из массива
        Node* newNode = createNode(mas[i]);
        // Если список пустой, новый узел становится первым
        if (*head == NULL)
        {
            *head = newNode;
        }
        else
        {
            // Добавляем новый узел после последнего элемента
            tail->next = newNode;
        }
        // Обновляем указатель на последний элемент
        tail = newNode;
    }
}

int findMax(Node* head)
{
    if (!head) return 1;
    int m = head->value;
    for (Node* p = head->next; p; p = p->next)
        if (p->value > m) m = p->value;
    return m;
}

// ============================================================
//                     Генерация данных
// ============================================================
// Создание массива с заданным типом данных
int* createArray(int size, int minVal, int maxVal, int type)
{
    // Объявляем переменные для циклов.
    int i, j;
    // Объявляем временную переменную для обмена значениями.
    int temp;
    // Проверяем, чтобы размер массива был положительным.
    // Если размер меньше или равен нулю, массив создавать нельзя.
    if (size <= 0)
        return NULL; // Возвращаем NULL, то есть массив не создан.
    // Проверяем, не перепутаны ли минимальная и максимальная границы.
    if (minVal > maxVal)
    {
        // Сохраняем минимальное значение во временную переменную.
        temp = minVal;
        // На место минимального записываем максимальное.
        minVal = maxVal;
        // На место максимального записываем сохранённое значение.
        maxVal = temp;
    }
    // Выделяем динамическую память для массива.
    int* arr = (int*)malloc(size * sizeof(int));
    // Проверяем, удалось ли выделить память.
    if (arr == NULL)
        return NULL; // Если памяти нет, завершаем функцию.
    // Заполняем массив случайными числами.
    for (i = 0; i < size; i++)
        // Генерируем число от minVal до maxVal включительно.
        arr[i] = minVal + rand() % (maxVal - minVal + 1);
    // Если type равен 1, создаём массив в обратном порядке (по убыванию).
    if (type == 1)
    {
        // Внешний цикл отвечает за количество проходов по массиву.
        for (i = 0; i < size - 1; i++)
        {
            // Внутренний цикл сравнивает соседние элементы.
            // С каждым проходом проверяем на один элемент меньше.
            for (j = 0; j < size - 1 - i; j++)
            {
                // Если текущий элемент меньше следующего,
                // меняем их местами, чтобы большее число оказалось раньше.
                if (arr[j] < arr[j + 1])
                {
                    // Сохраняем текущее значение во временную переменную.
                    temp = arr[j];
                    // На место текущего элемента записываем следующий.
                    arr[j] = arr[j + 1];
                    // На место следующего записываем сохранённое значение.
                    arr[j + 1] = temp;
                }
            }
        }
    }
    // Если type равен 2, создаём почти отсортированный массив.
    else if (type == 2)
    {
        // Сначала сортируем массив по возрастанию.
        for (i = 0; i < size - 1; i++)
        {
            // Проходим по соседним элементам массива.
            for (j = 0; j < size - 1 - i; j++)
            {
                // Если предыдущий элемент больше следующего,
                // меняем их местами.
                if (arr[j] > arr[j + 1])
                {
                    // Сохраняем текущее значение.
                    temp = arr[j];
                    // Меняем соседние элементы местами.
                    arr[j] = arr[j + 1];
                    arr[j + 1] = temp;
                }
            }
        }
        // Определяем количество случайных обменов.
        // Берём одну десятую от размера массива.
        int changes = size / 10;
        // Если массив содержит больше одного элемента,
        // но количество обменов получилось меньше одного,
        // устанавливаем хотя бы один обмен.
        if (changes < 1 && size > 1)
            changes = 1;
        // Выполняем заданное количество случайных обменов.
        for (i = 0; i < changes; i++)
        {
            // Выбираем случайный индекс первого элемента.
            // Индекс будет находиться от 0 до size - 1.
            int a = rand() % size;
            // Выбираем случайный индекс второго элемента.
            int b = rand() % size;
            // Сохраняем первый элемент.
            temp = arr[a];
            // На место первого элемента записываем второй.
            arr[a] = arr[b];
            // На место второго записываем сохранённый первый.
            arr[b] = temp;
        }
    }
    // Если type равен 3, создаём массив с небольшим количеством
    // возможных значений (много повторяющихся элементов).
    else if (type == 3)
    {
        // Создаём обычный массив из трёх элементов.
        // В нём будут храниться три случайных значения.
        int values[3];
        // Заполняем массив values тремя случайными числами.
        for (i = 0; i < 3; i++)
            values[i] = minVal + rand() % (maxVal - minVal + 1);
        // Заполняем основной массив значениями из массива values.
        for (i = 0; i < size; i++)
            // Случайно выбираем один из трёх элементов values.
            arr[i] = values[rand() % 3];
    }
    // Возвращаем указатель на созданный и заполненный массив.
    return arr;
}
//!!!!Нужно сгенерировать данные , что бы увидеть результат!!!.
void generateNewData()
{
    //Тут задается общее количество переменных. и генерируются данные
    const int SIZE = 16;
    // Создаём массив со случайными данными
        int* arr = createArray(SIZE, g.genMin, g.genMax, g.arrayType);
        if (arr == NULL)
            return;
        // Создаём связный список из массива
        buildListFromArray(&g.head, arr, SIZE);
        // Инициализация состояния g
        g.size = SIZE;
        g.maxValue = findMax(g.head);
        if (g.maxValue < 1)
            g.maxValue = 1;
        // Освобождаем память массива
        free(arr);
    }

// ============================================================
void resetAlgorithmState()
{
    g.pass         = 0;
    g.iNode        = g.head;
    g.jNode        = nullptr;
    g.minNode      = nullptr;
    g.key          = 0;
    g.innerStarted = false;
    g.swapPending  = false;

    g.comparing1   = nullptr;
    g.comparing2   = nullptr;

    g.phase        = PhaseMove;
    g.blinkLeft    = 0;

    g.comparisons  = 0;
    g.swaps        = 0;

    g.running      = false;
    g.finished     = false;
}

// ============================================================
//          ПОШАГОВЫЕ АЛГОРИТМЫ С ФАЗАМИ ВИЗУАЛИЗАЦИИ
//
//  Типичный цикл одного сравнения:
//    PhaseMove  → показали, куда переехали индексы (зелёный/жёлтый)
//    PhaseBlink → мигаем пару красным
//    PhaseAction→ делаем сравнение/обмен и готовим следующий ход
// ============================================================

void startBlink(Node* a, Node* b)
{
    g.comparing1 = a;
    g.comparing2 = b;
    g.blinkLeft  = 5;          // количество переключений
    g.phase      = PhaseBlink;
}

// -------------------- Bubble --------------------
bool stepBubble()
{
    if (!g.head || g.size < 2) return true;

    // --- PhaseMove: двигаем j ---
    if (g.phase == PhaseMove) {
        if (!g.innerStarted) {
            g.jNode = g.head;
            g.innerStarted = true;
            // показали начальное положение j
            return false;
        }

        if (g.jNode && g.jNode->next) {
            // Готовимся сравнивать текущую пару → запускаем мигание
            startBlink(g.jNode, g.jNode->next);
            return false;
        }

        // Конец прохода
        g.pass++;
        g.innerStarted = false;
        g.jNode = nullptr;
        g.comparing1 = g.comparing2 = nullptr;

        if (g.pass >= g.size - 1)
            return true;

        g.phase = PhaseMove;
        return false;
    }

    // --- PhaseBlink обрабатывается в onTimer (просто мигаем) ---

    // --- PhaseAction: реальное сравнение ---
    if (g.phase == PhaseAction) {
        g.comparing1 = g.jNode;
        g.comparing2 = g.jNode->next;
        g.comparisons++;

        if (g.jNode->value > g.jNode->next->value) {
            std::swap(g.jNode->value, g.jNode->next->value);
            g.swaps++;
        }

        // Сдвигаем j дальше
        g.jNode = g.jNode->next;
        g.comparing1 = g.comparing2 = nullptr;
        g.phase = PhaseMove;       // следующий тик покажет новое положение j
        return false;
    }

    return false;
}

// -------------------- Selection Sort (сортировка выбором) -----------------
// Выполнение сортировки выбором с визуализацией
// Возвращает 0, если сортировка ещё продолжается.
// Возвращает 1, если сортировка завершена.
int someSort()
{
    // Проверяем, существует ли список и есть ли в нём хотя бы два элемента.
    // Если список пустой или содержит один элемент, сортировать нечего.
    if (!g.head || g.size < 2)
        return 1;
    // Проверяем, находится ли программа на фазе перемещения.
    if (g.phase == PhaseMove)
    {
        // Проверяем, начался ли поиск минимального элемента.
        // Если innerStarted == false, значит, начинаем новый проход.
        if (!g.innerStarted)
        {
            // Проверяем, существует ли текущий элемент и есть ли после него следующий элемент.
            // Если следующего элемента нет, сортировка закончена.
            if (!g.iNode || !g.iNode->next)
                return 1;
            // Считаем текущий элемент временным минимумом.
            g.minNode = g.iNode;
            // Устанавливаем указатель на следующий элемент.
            // С него начнётся поиск настоящего минимального значения.
            g.jNode = g.iNode->next;
            // Запоминаем, что поиск минимального элемента уже начался.
            g.innerStarted = true;
            // Возвращаем 0, потому что сортировка ещё не закончена.
            return 0;
        }
        // Проверяем, существует ли элемент, с которым нужно сравнить минимум.
        if (g.jNode)
        {
            // Запускаем мигание двух сравниваемых элементов:
            // найденного минимума и текущего проверяемого элемента.
            startBlink(g.minNode, g.jNode);
            // Пока выполняется визуальное выделение, не переходим к следующему действию.
            return 0;
        }
        // Проверяем, отличается ли найденный минимум от текущего элемента.
        // Если отличается, значит, нужно поменять их значения местами.
        if (g.minNode != g.iNode)
        {
            // Запоминаем, что нужно выполнить обмен.
            g.swapPending = true;
            // Подсвечиваем текущий элемент и найденный минимум.
            startBlink(g.iNode, g.minNode);
            // Ждём завершения визуального выделения.
            return 0;
        }
        // Переходим к следующему элементу списка.
        // Он станет новой текущей позицией сортировки.
        g.iNode = g.iNode->next;
        // Сбрасываем указатель на проверяемый элемент.
        g.jNode = NULL;
        // Сбрасываем указатель на минимальный элемент.
        g.minNode = NULL;
        // Отмечаем, что поиск минимума для нового прохода ещё не начат.
        g.innerStarted = false;
        // Проверяем, остались ли элементы, которые нужно сортировать.
        // Если текущего элемента нет или он последний, сортировка закончена.
        if (!g.iNode || !g.iNode->next)
            return 1;
        // Сортировка ещё продолжается.
        return 0;
    }
    // Проверяем, наступила ли фаза выполнения действия.
    if (g.phase == PhaseAction)
    {
        // Проверяем, нужно ли выполнить обмен элементов.
        if (g.swapPending)
        {
            // Сохраняем значение текущего элемента во временную переменную.
            int temp = g.iNode->value;
            // Записываем значение минимального элемента на место текущего элемента.
            g.iNode->value = g.minNode->value;
            // Записываем сохранённое значение на место минимального элемента.
            // Таким образом, значения элементов меняются местами.
            g.minNode->value = temp;
            // Увеличиваем счётчик выполненных обменов на единицу.
            g.swaps++;
            // Сбрасываем признак ожидающего обмена.
            g.swapPending = false;
            // Переходим к следующему элементу списка.
            g.iNode = g.iNode->next;
            // Сбрасываем указатель на проверяемый элемент.
            g.jNode = NULL;
            // Сбрасываем указатель на минимальный элемент.
            g.minNode = NULL;
            // Разрешаем начать новый поиск минимального элемента.
            g.innerStarted = false;
            // Убираем указатель на первый подсвечиваемый элемент.
            g.comparing1 = NULL;
            // Убираем указатель на второй подсвечиваемый элемент.
            g.comparing2 = NULL;
            // Возвращаем программу к фазе перемещения.
            g.phase = PhaseMove;
            // Проверяем, остались ли элементы для сортировки.
            if (!g.iNode || !g.iNode->next)
                return 1;
            // Сортировка ещё не закончена.
            return 0;
        }
        // Увеличиваем счётчик сравнений на единицу.
        // Сейчас сравниваются значения g.jNode и g.minNode.
        g.comparisons++;
        // Проверяем, меньше ли текущий проверяемый элемент
        // уже найденного минимального элемента.
        if (g.jNode->value < g.minNode->value)
            // Если меньше, запоминаем его как новый минимум.
            g.minNode = g.jNode;
        // Переходим к следующему элементу списка,
        // чтобы продолжить поиск минимального значения.
        g.jNode = g.jNode->next;
        // Сбрасываем указатель первого сравниваемого элемента.
        g.comparing1 = NULL;
        // Сбрасываем указатель второго сравниваемого элемента.
        g.comparing2 = NULL;
        // После сравнения возвращаемся к фазе перемещения.
        g.phase = PhaseMove;
        // Сортировка ещё продолжается.
        return 0;
    }
    // Если ни одна из проверенных фаз не подошла,
    // возвращаем 0 и продолжаем работу программы.
    return 0;
}

// ============================================================
//                   Рисуем bars. Эту функцию смотрим внимательно
// ============================================================

void drawBars(QPainter &p, int w, int h)
{
    p.fillRect(0, 0, w, h, QColor(24, 24, 30));

    if (!g.head || g.size == 0) return;

    int gap = 3;
    int barW = (w - 24) / g.size - gap;
    if (barW < 6) barW = 6;

    int maxH = h - 52;
    int x = 12;

    bool blinkOn = (g.blinkLeft % 2 == 1);

    for (Node* node = g.head; node; node = node->next) {
        int barH = (node->value * maxH) / g.maxValue;
        if (barH < 4) barH = 4;
        int y = h - barH - 32;

        QColor color(55, 140, 210);   // обычный

        // Жёлтый — внутренний индекс j
        if (node == g.jNode)
            color = QColor(240, 190, 40);

        // Зелёный — внешний индекс i (приоритет выше)
        if (node == g.iNode)
            color = QColor(45, 185, 85);

        // Красный — сравнение / мигание (самый высокий приоритет)
        if (node == g.comparing1 || node == g.comparing2) {
            if (g.phase == PhaseBlink && g.blinkLeft > 0)
                color = blinkOn ? QColor(255, 65, 65) : QColor(90, 30, 30);
            else
                color = QColor(230, 60, 60);
        }

        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(x, y, barW, barH, 4, 4);

        // значение
        p.setPen(QColor(220, 220, 220));
        p.setFont(QFont("Segoe UI", 9));
        p.drawText(x - 1, h - 24, barW + 2, 18,
                   Qt::AlignHCenter | Qt::AlignTop,
                   QString::number(node->value));

        x += barW + gap;
    }

    // Легенда
    p.setPen(QColor(160, 160, 160));
    p.setFont(QFont("Segoe UI", 10));
    p.drawText(12, 18, "Зелёный = i (внешний)    Жёлтый = j (внутренний)    Красный + мигание = сравнение");
}

// ============================================================
//                    Здесь виджеты. Нужны нам для организации визуального интерфейса. Это Классы.
// ============================================================

class Canvas : public QWidget
{
    Q_OBJECT
public:
    explicit Canvas(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(330);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        drawBars(p, width(), height());
    }
};

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    //Создаем окно
    MainWindow(QWidget *parent = nullptr) : QWidget(parent)
    {
        setWindowTitle("Визуализация сортировок — наглядные индексы (Qt 5.15)");
        resize(960, 660);

        comboAlgo = new QComboBox;
        comboAlgo->addItem("Bubble Sort");
        comboAlgo->addItem("Selection Sort");



        comboType = new QComboBox;
        comboType->addItem("Случайный");
        comboType->addItem("Обратный порядок");
        comboType->addItem("Почти отсортированный");
        comboType->addItem("Мало уникальных");

        spinMin = new QSpinBox;
        spinMin->setRange(1, 999);
        spinMin->setValue(5);
        spinMin->setPrefix("от ");

        spinMax = new QSpinBox;
        spinMax->setRange(1, 999);
        spinMax->setValue(99);
        spinMax->setPrefix("до ");

        btnGenerate = new QPushButton("Сгенерировать");

        sliderSpeed = new QSlider(Qt::Horizontal);
        sliderSpeed->setRange(50, 800);
        sliderSpeed->setValue(220);
        sliderSpeed->setMinimumWidth(150);
        lblSpeed = new QLabel("220 мс");

        btnStart = new QPushButton("Старт");
        btnPause = new QPushButton("Пауза");
        btnReset = new QPushButton("Сброс");

        statsLabel = new QLabel;
        statsLabel->setStyleSheet("font-size: 14px; color: #e0e0e0; padding: 4px;");

        canvas = new Canvas;

        QHBoxLayout *row1 = new QHBoxLayout;
        row1->addWidget(new QLabel("Алгоритм:"));
        row1->addWidget(comboAlgo);
        row1->addSpacing(12);
        row1->addWidget(new QLabel("Тип:"));
        row1->addWidget(comboType);
        row1->addSpacing(8);
        row1->addWidget(spinMin);
        row1->addWidget(spinMax);
        row1->addWidget(btnGenerate);
        row1->addStretch();

        QHBoxLayout *row2 = new QHBoxLayout;
        row2->addWidget(new QLabel("Скорость:"));
        row2->addWidget(sliderSpeed);
        row2->addWidget(lblSpeed);
        row2->addSpacing(20);
        row2->addWidget(btnStart);
        row2->addWidget(btnPause);
        row2->addWidget(btnReset);
        row2->addStretch();

        QVBoxLayout *mainLay = new QVBoxLayout(this);
        mainLay->addLayout(row1);
        mainLay->addLayout(row2);
        mainLay->addWidget(statsLabel);
        mainLay->addWidget(canvas, 1);

        timer = new QTimer(this);

        connect(timer, &QTimer::timeout, this, &MainWindow::onTimer);

        connect(btnStart,    &QPushButton::clicked, this, &MainWindow::onStart);
        connect(btnPause,    &QPushButton::clicked, this, &MainWindow::onPause);
        connect(btnReset,    &QPushButton::clicked, this, &MainWindow::onReset);
        connect(btnGenerate, &QPushButton::clicked, this, &MainWindow::onGenerate);
        connect(comboAlgo,   QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &MainWindow::onAlgoChanged);
        connect(sliderSpeed, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);

        g.head = nullptr;
        g.genMin = 5;
        g.genMax = 99;
        g.arrayType = 0;
        g.speedMs = 220;
        g.algo = 0;

        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
    }

    ~MainWindow() { clearList(&(g.head)); }

private slots:
    void onTimer()
    {
        if (!g.running || g.finished) return;

        // ----- Фаза мигания -----
        if (g.phase == PhaseBlink) {
            if (g.blinkLeft > 0) {
                g.blinkLeft--;
                canvas->update();
                return;
            }
            // Мигание закончилось → переходим к действию
            g.phase = PhaseAction;
            // сразу выполняем действие в этом же тике
        }

        // ----- Движение индексов или действие -----
        bool done = false;

        // Разберитесь, как работает оператор switch!!!!!!!

        switch (g.algo) {
        case 0: done = stepBubble();     break;
        case 1: done = someSort();       break;
        }

        updateStats();
        canvas->update();

        if (done) {
            g.finished = true;
            g.running  = false;
            timer->stop();
            btnStart->setText("Старт");
            statsLabel->setText(statsLabel->text() + "   Готово");
        }
    }

    void onStart()
    {
        if (g.finished) {
            resetAlgorithmState();
            canvas->update();
        }
        g.running  = true;
        g.finished = false;
        timer->start(g.speedMs);
        btnStart->setText("Идёт...");
    }

    void onPause()
    {
        if (!g.running) return;
        g.running = false;
        timer->stop();
        btnStart->setText("Старт");
    }

    void onReset()
    {
        timer->stop();
        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
        btnStart->setText("Старт");
    }

    void onGenerate()
    {
        timer->stop();
        g.genMin    = spinMin->value();
        g.genMax    = spinMax->value();
        g.arrayType = comboType->currentIndex();
        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
        btnStart->setText("Старт");
    }

    void onAlgoChanged(int index)
    {
        g.algo = index;
        onReset();
    }

    void onSpeedChanged(int value)
    {
        g.speedMs = value;
        lblSpeed->setText(QString("%1 мс").arg(value));
        if (g.running)
            timer->setInterval(value);
    }

private:
    //Обновление статуса
    void updateStats()
    {
        // что здесь объявляем????
        const char* names[] = {"Bubble Sort", "Selection Sort"};

        statsLabel->setText(
            QString("[%1]   Сравнений: %2    Обменов: %3    Элементов: %4")
                .arg(names[g.algo])
                .arg(g.comparisons)
                .arg(g.swaps)
                .arg(g.size));
    }

    //Объявляем указатели на виджеты
    QComboBox   *comboAlgo;
    QComboBox   *comboType;
    QSpinBox    *spinMin;
    QSpinBox    *spinMax;
    QPushButton *btnGenerate;
    QSlider     *sliderSpeed;
    QLabel      *lblSpeed;
    QPushButton *btnStart;
    QPushButton *btnPause;
    QPushButton *btnReset;
    QLabel      *statsLabel;
    Canvas      *canvas;
    QTimer      *timer;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setStyle("Fusion");

    MainWindow w;
    w.show();

    return app.exec();
}

#include "main.moc"