/**
 * @file main.cpp
 * @brief игра Судоку.
 * Генератор пазлов, проверка единственности и интерактивный консольный
 * интерфейс на базе FTXUI.
 */

#include <algorithm>
#include <array>
#include <bitset>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/screen.hpp>

using namespace ftxui;

/**
 * @brief Отдельная ячейка игрового поля.
 */
struct SudokuCell {
  int value = 0;         /**< 0 пусто, 1-9 заполнено */
  bool is_fixed = false; /**< Является ли ячейка начальной подсказкой */
};

/** Представление сетки судоку 9x9 */
using Grid = std::array<std::array<SudokuCell, 9>, 9>;

/**
 * @brief Вычисляет индекс квадрата 3x3 на основе координат.
 * @param row Индекс строки (0-8).
 * @param col Индекс столбца (0-8).
 * @return int Индекс блока от 0 до 8.
 */
static inline int BoxIndex(int row, int col) {
  return (row / 3) * 3 + (col / 3);
}

/**
 * @brief Структура Solver для анализа поля.
 * Используется для нахождения решений методом бэктрекинга.
 */
struct Solver {
  std::array<std::array<int, 9>, 9>
      g{}; /**< Внутренний массив чисел для расчетов */
  std::array<std::bitset<10>, 9> rows;
  std::array<std::bitset<10>, 9> cols;
  std::array<std::bitset<10>, 9> boxes;

  /**
   * @brief Загружает состояние игрового поля в структуры солвера.
   * @param src Ссылка на текущую игровую сетку типа Grid.
   */
  void LoadFrom(const Grid& src) {
    for (int i = 0; i < 9; ++i) {
      rows[i].reset();
      cols[i].reset();
      boxes[i].reset();
    }
    for (int r = 0; r < 9; ++r) {
      for (int c = 0; c < 9; ++c) {
        int v = src[r][c].value;
        g[r][c] = v;
        if (v != 0) {
          rows[r].set(v);
          cols[c].set(v);
          boxes[BoxIndex(r, c)].set(v);
        }
      }
    }
  }

  /**
   * @brief Проверяет возможность установки числа в ячейку.
   * @param r Индекс строки. @param c Индекс столбца. @param num Проверяемое
   * число.
   * @return true Если установка числа не нарушает правила.
   */
  bool Safe(int r, int c, int num) const {
    return !rows[r].test(num) && !cols[c].test(num) &&
           !boxes[BoxIndex(r, c)].test(num);
  }

  /**
   * @brief Находит координаты первой пустой ячейки.
   * @return std::pair<int,int> Пара {строка, столбец}. Если пустых нет,
   * возвращает {-1, -1}.
   */
  std::pair<int, int> FirstEmpty() const {
    for (int r = 0; r < 9; ++r)
      for (int c = 0; c < 9; ++c)
        if (g[r][c] == 0) return {r, c};
    return {-1, -1};
  }

  /**
   * @brief Подсчитывает количество ррешений пазла.
   * @param count Ссылка на переменную-счетчик найденных решений.
   * @param limit Максимальное число решений для поиска (жоска оптимизируем).
   */
  void CountSolutions(int& count, int limit = 2) {
    if (count >= limit) return;

    auto [row, col] = FirstEmpty();
    if (row == -1) {
      ++count;
      return;
    }

    int bi = BoxIndex(row, col);
    for (int num = 1; num <= 9; ++num) {
      if (Safe(row, col, num)) {
        g[row][col] = num;
        rows[row].set(num);
        cols[col].set(num);
        boxes[bi].set(num);

        CountSolutions(count, limit);

        g[row][col] = 0;
        rows[row].reset(num);
        cols[col].reset(num);
        boxes[bi].reset(num);

        if (count >= limit) return;
      }
    }
  }

  /**
   * @brief Публичный метод для получения количества решений текущей сетки.
   * @param limit Ограничение поиска.
   * @return int Количество найденных решений (до указанного лимита).
   */
  int Solutions(int limit = 2) {
    int cnt = 0;
    CountSolutions(cnt, limit);
    return cnt;
  }
};

/**
 * @brief Функция для случайного заполнения сетки числами.
 * Это база для генерации пазла.
 * @param g Сетка чисел. @param rs Битсеты строк. @param cs Битсеты столбцов.
 * @param bs Битсеты блоков. @param rng Генератор случайных чисел.
 * @return true Если удалось сгенерировать полную корректную сетку.
 */
static bool FillGridRandom(
    std::array<std::array<int, 9>, 9>& g, std::array<std::bitset<10>, 9>& rs,
    std::array<std::bitset<10>, 9>& cs, std::array<std::bitset<10>, 9>& bs,
    std::mt19937& rng)  // тут крутой вихрь Мерсенна, забываю имя
{
  int row = -1, col = -1;
  for (int r = 0; r < 9 && row == -1; ++r)
    for (int c = 0; c < 9 && row == -1; ++c)
      if (g[r][c] == 0) {
        row = r;
        col = c;
      }

  if (row == -1) return true;

  std::array<int, 9> nums = {1, 2, 3, 4, 5, 6, 7, 8, 9};
  std::shuffle(nums.begin(), nums.end(), rng);

  int bi = BoxIndex(row, col);
  for (int num : nums) {
    if (!rs[row].test(num) && !cs[col].test(num) && !bs[bi].test(num)) {
      g[row][col] = num;
      rs[row].set(num);
      cs[col].set(num);
      bs[bi].set(num);

      if (FillGridRandom(g, rs, cs, bs, rng)) return true;

      g[row][col] = 0;
      rs[row].reset(num);
      cs[col].reset(num);
      bs[bi].reset(num);
    }
  }
  return false;
}

/**
 * @brief Основной класс SudokuBoard, инкапсулирующий логику игрового поля.
 */
class SudokuBoard {
 private:
  Grid grid;
  std::array<std::bitset<10>, 9> rows_lk, cols_lk, boxes_lk;

  /**
   * @brief Перестраивает вспомогательные битсеты на основе текущих значений
   * ячеек.
   */
  void RebuildLookups() {
    for (int i = 0; i < 9; ++i) {
      rows_lk[i].reset();
      cols_lk[i].reset();
      boxes_lk[i].reset();
    }
    for (int r = 0; r < 9; ++r) {
      for (int c = 0; c < 9; ++c) {
        int v = grid[r][c].value;
        if (v != 0) {
          rows_lk[r].set(v);
          cols_lk[c].set(v);
          boxes_lk[BoxIndex(r, c)].set(v);
        }
      }
    }
  }

 public:
  /**
   * @brief Конструктор. Инициализирует пустую доску.
   */
  SudokuBoard() { Reset(); }

  /**
   * @brief Сбрасывает состояние поля до абсолютно пустого.
   */
  void Reset() {
    for (auto& row : grid)
      for (auto& cell : row) cell = SudokuCell{};
    RebuildLookups();
  }

  /**
   * @brief Возвращает числовое значение ячейки по координатам.
   * @param r Строка. @param c Столбец.
   * @return int Значение от 0 до 9).
   */
  int GetCell(int r, int c) const {
    if (r < 0 || r > 8 || c < 0 || c > 8) return 0;
    return grid[r][c].value;
  }

  /**
   * @brief Является ли ячейка начальной подсказкой.
   * @param r Строка. @param c Столбец.
   * @return true Если ячейку нельзя редактировать.
   */
  bool IsCellFixed(int r, int c) const {
    if (r < 0 || r > 8 || c < 0 || c > 8) return false;
    return grid[r][c].is_fixed;
  }

  /**
   * @brief Устанавливает число в ячейку.
   * @param row Строка. @param col Столбец. @param num Устанавливаемое число от
   * 0 до 9).
   * @throws std::out_of_range Если координаты вне диапазона 0-8.
   * @throws std::invalid_argument Если число вне диапазона 0-9.
   * @throws std::runtime_error Если попытка изменить фиксированную ячейку.
   */
  void SetCell(int row, int col, int num) {
    if (row < 0 || row > 8 || col < 0 || col > 8)
      throw std::out_of_range("Координаты вне поля");
    if (num < 0 || num > 9) throw std::invalid_argument("Некорректное число");
    if (grid[row][col].is_fixed)
      throw std::runtime_error("Начальную подсказку нельзя изменить");

    int old = grid[row][col].value;
    int bi = BoxIndex(row, col);

    if (old != 0) {
      rows_lk[row].reset(old);
      cols_lk[col].reset(old);
      boxes_lk[bi].reset(old);
    }
    grid[row][col].value = num;
    if (num != 0) {
      rows_lk[row].set(num);
      cols_lk[col].set(num);
      boxes_lk[bi].set(num);
    }
  }

  /**
   * @brief Проверяет наличие дубликатов для числа в ячейке.
   * @param row Строка. @param col Столбец.
   * @return true Если число нарушает правила в строке, столбце или блоке.
   */
  bool IsConflict(int row, int col) const {
    int val = grid[row][col].value;
    if (val == 0) return false;
    for (int c = 0; c < 9; ++c)
      if (c != col && grid[row][c].value == val) return true;
    for (int r = 0; r < 9; ++r)
      if (r != row && grid[r][col].value == val) return true;
    int br = (row / 3) * 3, bc = (col / 3) * 3;
    for (int dr = 0; dr < 3; ++dr)
      for (int dc = 0; dc < 3; ++dc) {
        int rr = br + dr, cc = bc + dc;
        if ((rr != row || cc != col) && grid[rr][cc].value == val) return true;
      }
    return false;
  }

  /**
   * @brief Проверяет выполнение условий победы.
   * @return true Если всё поле заполнено без ошибок.
   */
  bool CheckVictory() const {
    for (int r = 0; r < 9; ++r)
      for (int c = 0; c < 9; ++c)
        if (grid[r][c].value == 0 || IsConflict(r, c)) return false;
    return true;
  }

  /**
   * @brief Генерирует новый пазл с единственным решением.
   * Использует симметричное удаление ячеек.
   * @param clues Примерное количество оставляемых подсказок.
   */
  void GeneratePuzzle(int clues = 33) {
    if (clues < 0 || clues > 81) {
      throw std::invalid_argument(
          "Некорректное количество подсказок. Должно быть от 0 до 81.");
    }
    Reset();
    std::random_device rd;
    std::mt19937 rng(rd());

    std::array<std::array<int, 9>, 9> full{};
    std::array<std::bitset<10>, 9> r_bits, c_bits, b_bits;
    FillGridRandom(full, r_bits, c_bits, b_bits, rng);

    for (int r = 0; r < 9; ++r)
      for (int c = 0; c < 9; ++c) grid[r][c].value = full[r][c];

    std::array<int, 81> order;
    for (int i = 0; i < 81; ++i) order[i] = i;
    std::shuffle(order.begin(), order.end(), rng);

    int filled = 81;
    Solver solver;

    for (int idx : order) {
      if (filled <= clues) break;

      int r1 = idx / 9, c1 = idx % 9;
      int r2 = 8 - r1, c2 = 8 - c1;
      bool same = (r1 == r2 && c1 == c2);

      if (grid[r1][c1].value == 0) continue;

      int backup1 = grid[r1][c1].value;
      int backup2 = grid[r2][c2].value;

      grid[r1][c1].value = 0;
      int would_remove = 1;
      if (!same && grid[r2][c2].value != 0) {
        grid[r2][c2].value = 0;
        would_remove = 2;
      }

      solver.LoadFrom(grid);
      if (solver.Solutions(2) == 1) {
        filled -= would_remove;
      } else {
        grid[r1][c1].value = backup1;
        grid[r2][c2].value = backup2;
      }
    }

    RebuildLookups();
    for (int r = 0; r < 9; ++r)
      for (int c = 0; c < 9; ++c) grid[r][c].is_fixed = (grid[r][c].value != 0);
  }
};

/**
 * @brief Самый современный и дорогостоящий интерфейс для новейших ААА-проектов.
 */
class SudokuGameApp {
 private:
  SudokuBoard board;   /**< Экземпляр игровой доски */
  int cursor_row = 0;  /**< Текущая строка курсора */
  int cursor_col = 0;  /**< Текущий столбец курсора */
  bool is_won = false; /**< Флаг состояния победы */
  std::string status_msg =
      "Стрелки - движение  │  1-9 - ввод  │  0/Backspace - стереть  │  N - "
      "новая игра";

  /**
   * @brief Запускает новую игру.
   */
  void NewGame() {
    board.GeneratePuzzle(33);
    cursor_row = 0;
    cursor_col = 0;
    is_won = false;
    status_msg =
        "Новая игра! Стрелки - движение  │  1-9 - ввод  │  0 - стереть";
  }

 public:
  /**
   * @brief Конструктор. Сразу генерирует первый пазл.
   */
  SudokuGameApp() { NewGame(); }

  /**
   * @brief Запускает основной цикл приложения.
   */
  void Run() {
    auto screen = ScreenInteractive::TerminalOutput();

    auto renderer = Renderer([&]() -> Element {
      if (is_won) {
        return vbox({
                   text(""),
                   text("  "
                        "╔═════════════════════════════════════════════════════"
                        "═══╗  ") |
                       bold | color(Color::Green) | center,
                   text("  ║         Жесть получилось, круто, я сам в шоке!    "
                        "     ║  ") |
                       bold | color(Color::Green) | center,
                   text("  ║       Решение найдено, поставьте 5 пожалуйста!!!  "
                        "     ║  ") |
                       color(Color::GreenLight) | center,
                   text("  "
                        "╚═════════════════════════════════════════════════════"
                        "═══╝  ") |
                       bold | color(Color::Green) | center,
                   text(""),
                   text("  Жмак N для новой игры  │  Жмак Esc для выхода  ") |
                       dim | color(Color::GrayLight) | center,
               }) |
               border | color(Color::Green) | center;
      }

      std::vector<Element> rows;
      for (int r = 0; r < 9; ++r) {
        std::vector<Element> cells;
        for (int c = 0; c < 9; ++c) {
          int val = board.GetCell(r, c);
          std::string txt = (val == 0) ? " " : std::to_string(val);

          Element cell = text(txt) | center | size(WIDTH, EQUAL, 3) |
                         size(HEIGHT, EQUAL, 1);

          bool cursor = (r == cursor_row && c == cursor_col);
          bool fixed = board.IsCellFixed(r, c);
          bool conflict = (!fixed && val != 0 && board.IsConflict(r, c));

          if (cursor) {
            cell = cell | bgcolor(Color::Blue) | color(Color::White) | bold;
          } else if (fixed) {
            cell = cell | bgcolor(Color::Black) | color(Color::White) | bold;
          } else if (conflict) {
            cell = cell | bgcolor(Color::RedLight) | color(Color::White) | bold;
          } else {
            cell = cell | bgcolor(Color::Black) | color(Color::Cyan);
          }

          cells.push_back(cell);

          if (c < 8) {
            if (c == 2 || c == 5)
              cells.push_back(separatorLight() | bgcolor(Color::Black) |
                              color(Color::GrayLight));
            else
              cells.push_back(separator() | bgcolor(Color::Black) |
                              color(Color::GrayDark));
          }
        }
        rows.push_back(hbox(std::move(cells)));

        if (r < 8) {
          if (r == 2 || r == 5)
            rows.push_back(separatorDouble() | bgcolor(Color::Black) |
                           color(Color::GrayLight));
          else
            rows.push_back(separator() | bgcolor(Color::Black) |
                           color(Color::GrayDark));
        }
      }

      return vbox({
          text(""),
          text("  --- Ультра современное модное крутое и продвинутое судоку "
               "для самых ---  ") |
              bold | color(Color::White) | center,
          text(""),
          vbox(std::move(rows)) | border | color(Color::GrayLight) | center,
          text(""),
          text(status_msg) | color(Color::Yellow) | center,
          text("    Жмак N для новой игры  │  Жмак Esc для выхода  ") | dim |
              color(Color::GrayDark) | center,
          text(""),
      });
    });

    auto handler = CatchEvent(renderer, [&](Event ev) -> bool {
      if (ev == Event::Escape) {
        screen.ExitLoopClosure()();
        return true;
      }

      if (ev.is_character() &&
          (ev.character() == "n" || ev.character() == "N")) {
        NewGame();
        return true;
      }

      if (is_won) return false;

      auto UpdateStatus = [&]() {
        status_msg =
            "Позиция: [" + std::to_string(cursor_row + 1) + ", " +
            std::to_string(cursor_col + 1) + "]" +
            "  │  1-9 - ввод  │  0/Backspace - стереть  │  N - новая игра";
      };

      if (ev == Event::ArrowUp) {
        cursor_row = (cursor_row + 8) % 9;
        UpdateStatus();
        return true;
      }
      if (ev == Event::ArrowDown) {
        cursor_row = (cursor_row + 1) % 9;
        UpdateStatus();
        return true;
      }
      if (ev == Event::ArrowLeft) {
        cursor_col = (cursor_col + 8) % 9;
        UpdateStatus();
        return true;
      }
      if (ev == Event::ArrowRight) {
        cursor_col = (cursor_col + 1) % 9;
        UpdateStatus();
        return true;
      }

      if (ev.is_character()) {
        const std::string& ch = ev.character();
        if (ch.size() == 1 && ch[0] >= '0' && ch[0] <= '9') {
          int num = ch[0] - '0';
          try {
            board.SetCell(cursor_row, cursor_col, num);
            if (board.CheckVictory()) {
              is_won = true;
            } else {
              UpdateStatus();
            }
          } catch (const std::exception& e) {
            status_msg = std::string(e.what());
          }
          return true;
        }
      }

      if (ev == Event::Backspace || ev == Event::Delete) {
        try {
          board.SetCell(cursor_row, cursor_col, 0);
          status_msg = "Ячейка очищена.  Позиция: [" +
                       std::to_string(cursor_row + 1) + ", " +
                       std::to_string(cursor_col + 1) + "]";
        } catch (const std::exception& e) {
          status_msg = std::string(e.what());
        }
        return true;
      }

      return false;
    });

    screen.Loop(handler);
  }
};

#ifndef BUILD_TESTS
/**
 * @brief Точка входа в программу.
 * @return int Код возврата.
 */
int main() {
#ifdef _WIN32
  SetConsoleOutputCP(65001);
  SetConsoleCP(65001);
#endif
  try {
    SudokuGameApp app;
    app.Run();
  } catch (const std::exception& e) {
    std::cerr << "Критическая ошибка: " << e.what() << "\n";
    return 1;
  }
  return 0;
}
#endif