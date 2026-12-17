#include <iostream>   // Ввод и вывод данных в консоль
#include <fstream>    // Работа с файлами
#include <cmath>      // Математические функции
#include <algorithm>  // Функция min
 
using namespace std;
 
const double PI = 3.14159265358979323846; // Число Пи
 
// Размер итогового SVG-изображения
const int WIDTH = 1400;
const int HEIGHT = 1000;
 
// Количество подразделений параметрической сетки
const int N = 20;
 
// Структура для хранения точки в трехмерном пространстве
struct Point {
    double x, y, z;
};
 
// Структура для хранения экранных координат
struct ScreenPoint {
    double x, y;
};
 
// Параметры масштабирования и положения изображения
double scale;
double offsetX;
double offsetY;
 
// Сложение двух трехмерных точек
Point add(Point a, Point b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
 
// Умножение точки на скаляр
Point mul(Point a, double k) {
    return {a.x * k, a.y * k, a.z * k};
}
 
// Вычитание одной точки из другой
Point sub(Point a, Point b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
 
// Угловые точки поверхности
Point P00 = {-2, 0, 0};
Point P10 = { 2, 0, 0};
Point P01 = {-2, 0, 3};
Point P11 = { 2, 0, 3};
 
// Нижняя граничная кривая - полуэллипс
Point ellipse(double u) {
    double t = PI * u;
    return {-2 * cos(t), sin(t), 0};
}
 
// Верхняя граница - участок гиперболы
Point hyperbola(double u) {
    double x = -2 + 4 * u;
    double y = 0.55 * (
        sqrt(1 + x * x / (1.2 * 1.2))
        - sqrt(1 + 4.0 / (1.2 * 1.2))
    );
    return {x, y, 3};
}
 
// Левая граничная кривая - дуга эллипса
Point arc(double v) {
    double t = PI * v;
    return {-2, 1.1 * sin(t), 1.5 * (1 - cos(t))};
}
 
// Правая граничная кривая - парабола
Point parabola(double v) {
    double z = 3 * v;
    return {2, -0.35 * z * (3 - z), z};
}
 
// Построение билинейной поверхности по четырем угловым точкам
Point bilinear(double u, double v) {
    Point a = mul(P00, (1 - u) * (1 - v));
    Point b = mul(P10, u * (1 - v));
    Point c = mul(P01, (1 - u) * v);
    Point d = mul(P11, u * v);
 
    return add(add(a, b), add(c, d));
}
 
// Вычисление точки линейной поверхности Кунса
Point coons(double u, double v) {
    // Вклад нижней и верхней граничных кривых
    Point c0 = mul(ellipse(u), 1 - v);
    Point c1 = mul(hyperbola(u), v);
 
    // Вклад левой и правой граничных кривых
    Point d0 = mul(arc(v), 1 - u);
    Point d1 = mul(parabola(v), u);
 
    // Билинейная составляющая для коррекции углов
    Point b = bilinear(u, v);
 
    // Суммирование граничных составляющих
    // и вычитание билинейной поверхности
    return sub(add(add(c0, c1), add(d0, d1)), b);
}
 
// Преобразование трехмерной точки в изометрическую проекцию
ScreenPoint projectIsometric(Point p) {
    double isoX = (p.x - p.y) * cos(PI / 6);
    // В SVG ось Y направлена вниз, поэтому вычитаем высоту.
    double isoY = (p.x + p.y) * sin(PI / 6) - p.z;
 
    // Масштабирование и перенос в экранную систему координат
    return {
        offsetX + isoX * scale,
        offsetY + isoY * scale
    };
}
 
// Расчет автоматического масштаба и положения поверхности
void calculateProjection() {
    double minX = 1e9, maxX = -1e9;
    double minY = 1e9, maxY = -1e9;
 
    // Учитывает координаты спроецированной точки
    auto includePoint = [&](Point p) {
        double x = (p.x - p.y) * cos(PI / 6);
        double y = (p.x + p.y) * sin(PI / 6) - p.z;
 
        minX = min(minX, x);
        maxX = max(maxX, x);
        minY = min(minY, y);
        maxY = max(maxY, y);
    };
 
    // Предварительно просматриваем точки всей поверхности
    for (int i = 0; i <= 100; i++) {
        for (int j = 0; j <= 100; j++) {
            double u = i / 100.0;
            double v = j / 100.0;
            includePoint(coons(u, v));
        }
    }
 
    // Дополнительно учитываем точки граничных кривых
    for (int i = 0; i <= 100; i++) {
        double t = i / 100.0;
        includePoint(ellipse(t));
        includePoint(hyperbola(t));
        includePoint(arc(t));
        includePoint(parabola(t));
    }
 
    // Отступы от границ изображения
    double topMargin = 100;
    double bottomMargin = 80;
    double sideMargin = 80;
 
    double availableWidth = WIDTH - 2 * sideMargin;
    double availableHeight = HEIGHT - topMargin - bottomMargin;
 
    double rangeX = maxX - minX;
    double rangeY = maxY - minY;
 
    // Выбираем масштаб, при котором объект помещается по обеим осям
    scale = min(availableWidth / rangeX, availableHeight / rangeY);
 
    // Центрируем изображение по горизонтали
    offsetX = sideMargin
        + (availableWidth - rangeX * scale) / 2
        - minX * scale;
 
    // Центрируем изображение по вертикали
    double freeSpaceY = availableHeight - rangeY * scale;
    offsetY = topMargin + freeSpaceY / 2 - minY * scale;
}
 
// Запись отрезка в SVG-файл
void drawLine(ofstream& file, Point a, Point b,
              const char* color, int width) {
    ScreenPoint p1 = projectIsometric(a);
    ScreenPoint p2 = projectIsometric(b);
 
    file << "<line x1=\"" << p1.x
         << "\" y1=\"" << p1.y
         << "\" x2=\"" << p2.x
         << "\" y2=\"" << p2.y
         << "\" stroke=\"" << color
         << "\" stroke-width=\"" << width
         << "\" stroke-linecap=\"round\" />\n";
}
 
int main() {
    // Создаем файл для сохранения изображения
    ofstream file("coons.svg");
 
    if (!file.is_open()) {
        cout << "Ошибка создания файла!" << endl;
        return 1;
    }
 
    // Рассчитываем масштаб и положение поверхности
    calculateProjection();
 
    // Записываем заголовок SVG-документа
    file << "<svg xmlns=\"http://www.w3.org/2000/svg\" "
         << "width=\"" << WIDTH << "\" height=\"" << HEIGHT
         << "\" viewBox=\"0 0 " << WIDTH << " " << HEIGHT << "\">\n";
 
    // Белый фон изображения
    file << "<rect width=\"100%\" height=\"100%\" fill=\"white\" />\n";
 
    // Заголовок изображения
    file << "<text x=\"" << WIDTH / 2
         << "\" y=\"50\" font-size=\"28\" text-anchor=\"middle\">"
         << "Поверхность Кунса</text>\n";
 
    // Построение линий сетки при фиксированном u
    for (int i = 0; i <= N; i++) {
        double u = i / (double)N;
 
        for (int j = 0; j < N; j++) {
            double v1 = j / (double)N;
            double v2 = (j + 1) / (double)N;
 
            Point p1 = coons(u, v1);
            Point p2 = coons(u, v2);
 
            drawLine(file, p1, p2, "#888888", 1);
        }
    }
 
    // Построение линий сетки при фиксированном v
    for (int j = 0; j <= N; j++) {
        double v = j / (double)N;
 
        for (int i = 0; i < N; i++) {
            double u1 = i / (double)N;
            double u2 = (i + 1) / (double)N;
 
            Point p1 = coons(u1, v);
            Point p2 = coons(u2, v);
 
            drawLine(file, p1, p2, "#888888", 1);
        }
    }
 
    // Отрисовка четырех граничных кривых отдельными цветами
    for (int i = 0; i < N; i++) {
        double t1 = i / (double)N;
        double t2 = (i + 1) / (double)N;
 
        drawLine(file, ellipse(t1),   ellipse(t2),   "red",    3);
        drawLine(file, hyperbola(t1), hyperbola(t2), "blue",   3);
        drawLine(file, arc(t1),       arc(t2),       "green",  3);
        drawLine(file, parabola(t1),  parabola(t2),  "orange", 3);
    }
 
    // Завершаем SVG-документ и закрываем файл
    file << "</svg>\n";
    file.close();
 
    cout << "Изображение успешно создано!" << endl;
    cout << "Размер: " << WIDTH << " x " << HEIGHT << endl;
    cout << "Файл сохранен: coons.svg" << endl;
 
    return 0;
}
