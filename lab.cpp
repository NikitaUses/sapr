#include <iostream>
#include <fstream>
#include <cmath>
#include <algorithm>

using namespace std;

const double PI = 3.14159265358979323846;

// Размер изображения
const int WIDTH = 1400;
const int HEIGHT = 1000;

// Количество делений сетки
const int N = 20;

// Трехмерная точка
struct Point {
    double x, y, z;
};

// Точка на экране
struct ScreenPoint {
    double x, y;
};

// Параметры проекции
double scale;
double offsetX;
double offsetY;

// Сложение точек
Point add(Point a, Point b) {
    return {
        a.x + b.x,
        a.y + b.y,
        a.z + b.z
    };
}

// Умножение точки на число
Point mul(Point a, double k) {
    return {
        a.x * k,
        a.y * k,
        a.z * k
    };
}

// Вычитание точек
Point sub(Point a, Point b) {
    return {
        a.x - b.x,
        a.y - b.y,
        a.z - b.z
    };
}

// Угловые точки поверхности
Point P00 = {-2, 0, 0};
Point P10 = { 2, 0, 0};
Point P01 = {-2, 0, 3};
Point P11 = { 2, 0, 3};

// Нижняя граница — эллипс
Point ellipse(double u) {
    double t = PI * u;

    return {
        -2 * cos(t),
        sin(t),
        0
    };
}

// Верхняя граница — гипербола
Point hyperbola(double u) {
    double x = -2 + 4 * u;

    double y = 0.55 * (
        sqrt(1 + x * x / (1.2 * 1.2)) -
        sqrt(1 + 4.0 / (1.2 * 1.2))
    );

    return {x, y, 3};
}

// Левая граница — дуга окружности
Point arc(double v) {
    double t = PI * v;

    return {
        -2,
        1.1 * sin(t),
        1.5 * (1 - cos(t))
    };
}

// Правая граница — парабола
Point parabola(double v) {
    double z = 3 * v;

    return {
        2,
        -0.35 * z * (3 - z),
        z
    };
}

// Билинейная интерполяция
Point bilinear(double u, double v) {

    Point a = mul(P00, (1 - u) * (1 - v));
    Point b = mul(P10, u * (1 - v));
    Point c = mul(P01, (1 - u) * v);
    Point d = mul(P11, u * v);

    return add(add(a, b), add(c, d));
}

// Построение поверхности Кунса
Point coons(double u, double v) {

    Point c0 = mul(ellipse(u), 1 - v);
    Point c1 = mul(hyperbola(u), v);

    Point d0 = mul(arc(v), 1 - u);
    Point d1 = mul(parabola(v), u);

    Point b = bilinear(u, v);

    return sub(
        add(add(c0, c1), add(d0, d1)),
        b
    );
}

// Изометрическая проекция
ScreenPoint project(Point p) {

    double isoX = (p.x - p.y) * cos(PI / 6);

    double isoY =
        (p.x + p.y) * sin(PI / 6) - p.z;

    return {
        offsetX + isoX * scale,
        offsetY - isoY * scale
    };
}

// Автоматический расчет масштаба и положения
void calculateProjection() {

    double minX = 1e9;
    double maxX = -1e9;
    double minY = 1e9;
    double maxY = -1e9;

    // Определение границ поверхности
    // Считаем по поверхности и по всем граничным кривым,
    // чтобы ничего не вылезло за пределы
    auto includePoint = [&](Point p) {
        double x = (p.x - p.y) * cos(PI / 6);
        double y = (p.x + p.y) * sin(PI / 6) - p.z;

        minX = min(minX, x);
        maxX = max(maxX, x);
        minY = min(minY, y);
        maxY = max(maxY, y);
    };

    for (int i = 0; i <= 100; i++) {
        for (int j = 0; j <= 100; j++) {

            double u = (double)i / 100;
            double v = (double)j / 100;

            includePoint(coons(u, v));
        }
    }

    // Граничные кривые (на случай, если Кунс где-то чуть иначе)
    for (int i = 0; i <= 100; i++) {
        double t = (double)i / 100;

        includePoint(ellipse(t));
        includePoint(hyperbola(t));
        includePoint(arc(t));
        includePoint(parabola(t));
    }

    // Доступная область изображения (с запасом)
    double topMargin    = 100;
    double bottomMargin = 80;
    double sideMargin   = 80;

    double availableWidth  = WIDTH  - 2 * sideMargin;
    double availableHeight = HEIGHT - topMargin - bottomMargin;

    double rangeX = maxX - minX;
    double rangeY = maxY - minY;

    // Автоматический подбор масштаба
    scale = min(
        availableWidth  / rangeX,
        availableHeight / rangeY
    );

    // Центрирование по X
    offsetX = sideMargin + (availableWidth - rangeX * scale) / 2 - minX * scale;

    // Центрирование по Y
    // В project(): screenY = offsetY - isoY * scale
    // Верхняя точка (maxY) должна быть на уровне topMargin + свободное место / 2
    // Нижняя точка (minY) — на уровне topMargin + свободное место / 2 + rangeY*scale
    double freeSpaceY = availableHeight - rangeY * scale;
    offsetY = topMargin + freeSpaceY / 2 + maxY * scale;
}

// Отрисовка линии SVG
void drawLine(
    ofstream& file,
    Point a,
    Point b,
    const char* color,
    int width
) {

    ScreenPoint p1 = project(a);
    ScreenPoint p2 = project(b);

    file << "<line x1=\"" << p1.x
         << "\" y1=\"" << p1.y
         << "\" x2=\"" << p2.x
         << "\" y2=\"" << p2.y
         << "\" stroke=\"" << color
         << "\" stroke-width=\"" << width
         << "\" stroke-linecap=\"round\" />\n";
}

int main() {

    ofstream file("coons.svg");

    if (!file.is_open()) {
        cout << "Ошибка создания файла!" << endl;
        return 1;
    }

    // Расчет параметров отображения
    calculateProjection();

    // Создание SVG
    file << "<svg xmlns=\"http://www.w3.org/2000/svg\" "
         << "width=\"" << WIDTH
         << "\" height=\"" << HEIGHT
         << "\" viewBox=\"0 0 "
         << WIDTH << " " << HEIGHT << "\">\n";

    // Белый фон
    file << "<rect width=\"100%\" height=\"100%\" "
         << "fill=\"white\" />\n";

    // Заголовок
    file << "<text x=\"" << WIDTH / 2
         << "\" y=\"50\" "
         << "font-size=\"28\" "
         << "text-anchor=\"middle\">"
         << "Поверхность Кунса"
         << "</text>\n";

    // Сетка вдоль параметра u
    for (int i = 0; i <= N; i++) {

        double u = (double)i / N;

        for (int j = 0; j < N; j++) {

            double v1 = (double)j / N;
            double v2 = (double)(j + 1) / N;

            Point a = coons(u, v1);
            Point b = coons(u, v2);

            drawLine(file, a, b, "#888888", 1);
        }
    }

    // Сетка вдоль параметра v
    for (int j = 0; j <= N; j++) {

        double v = (double)j / N;

        for (int i = 0; i < N; i++) {

            double u1 = (double)i / N;
            double u2 = (double)(i + 1) / N;

            Point a = coons(u1, v);
            Point b = coons(u2, v);

            drawLine(file, a, b, "#888888", 1);
        }
    }

    // Отрисовка граничных кривых
    for (int i = 0; i < N; i++) {

        double t1 = (double)i / N;
        double t2 = (double)(i + 1) / N;

        // Эллипс — красный
        drawLine(
            file,
            ellipse(t1),
            ellipse(t2),
            "red",
            3
        );

        // Гипербола — синий
        drawLine(
            file,
            hyperbola(t1),
            hyperbola(t2),
            "blue",
            3
        );

        // Дуга окружности — зеленая
        drawLine(
            file,
            arc(t1),
            arc(t2),
            "green",
            3
        );

        // Парабола — оранжевая
        drawLine(
            file,
            parabola(t1),
            parabola(t2),
            "orange",
            3
        );
    }

    file << "</svg>\n";

    file.close();

    cout << "Поверхность Кунса успешно построена!" << endl;
    cout << "Размер изображения: "
         << WIDTH << " x " << HEIGHT << endl;
    cout << "Файл сохранен: coons.svg" << endl;

    return 0;
}
