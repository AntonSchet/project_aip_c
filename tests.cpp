#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "main.cpp"

TEST_CASE("Тестирование логики SudokuBoard") {
  SudokuBoard board;

  SUBCASE("Сброс доски") {
    board.SetCell(0, 0, 5);
    board.Reset();
    CHECK(board.GetCell(0, 0) == 0);
  }

  SUBCASE("Установка значения (без исключений)") {
    CHECK_NOTHROW(board.SetCell(0, 0, 5));
    CHECK(board.GetCell(0, 0) == 5);

    //CHECK_NOTHROW(board.SetCell(0, 0, 6));
    //CHECK(board.GetCell(0, 0) != 6);
  }

  SUBCASE("Валидация границ и значений (Исключения)") {
    // Отрицательные тесты: передача неверных координат и значений
    CHECK_THROWS_AS(board.SetCell(9, 0, 5), std::out_of_range);
    CHECK_THROWS_AS(board.SetCell(0, -1, 5), std::out_of_range);
    CHECK_THROWS_AS(board.SetCell(-5, 4, 5), std::out_of_range);

    CHECK_THROWS_AS(board.SetCell(0, 0, 10), std::invalid_argument);
    CHECK_THROWS_AS(board.SetCell(0, 0, -1), std::invalid_argument);
  }

  SUBCASE("Конфликты") {
    board.SetCell(0, 0, 1);
    board.SetCell(0, 1, 1);
    CHECK(board.IsConflict(0, 0) == true);
    CHECK(board.IsConflict(0, 1) == true);
    board.Reset();
    board.SetCell(0, 0, 1);
    board.SetCell(1, 0, 2);
    CHECK(board.IsConflict(0, 0) == false);
    CHECK(board.IsConflict(1, 0) == false);
  }
}

TEST_CASE("Генерация пазла и фиксация ячеек") {
  SudokuBoard board;

  SUBCASE("На доске есть числа") {
    board.GeneratePuzzle(33);
    int count = 0;
    int fixed_r = -1, fixed_c = -1;

    for (int r = 0; r < 9; ++r) {
      for (int c = 0; c < 9; ++c) {
        if (board.GetCell(r, c) != 0) {
          count++;
          if (fixed_r == -1) {
            fixed_r = r;
            fixed_c = c;
          }
        }
      }
    }

    CHECK(count >= 17);
    if (fixed_r != -1) {
      CHECK(board.IsCellFixed(fixed_r, fixed_c) == true);
      CHECK_THROWS_AS(board.SetCell(fixed_r, fixed_c, 9), std::runtime_error);
    }
  }

  SUBCASE("Плохие параметры генерации") {
    CHECK_THROWS_AS(board.GeneratePuzzle(-5), std::invalid_argument);
    CHECK_THROWS_AS(board.GeneratePuzzle(100), std::invalid_argument);
  }
}