# Splay Tree

Репозиторий с домашним заданием на `splay tree`.

Нужно реализовать структуру данных "множество целых чисел" со следующими операциями:

- `insert x` - добавить `x`, если такого ключа еще нет;
- `delete x` - удалить `x`, если он есть;
- `exists x` - проверить, есть ли `x` в множестве;
- `next x` - вывести минимальный ключ, строго больший `x`;
- `prev x` - вывести максимальный ключ, строго меньший `x`.

Если для `next` или `prev` подходящего элемента нет, нужно вывести `none`.

## Что требуется

Нужно реализовать класс `SplaySet`, с указанными методами на основе своей реализации дерева.

Ожидается, что решение:

- не использует `std::set`, `std::map` и другие готовые сбалансированные контейнеры STL;
- работает за амортизированное `O(log n)` на операцию;
- корректно обрабатывает дубликаты;
- корректно освобождает память;
- проходит все тесты из репозитория.

Ограничения задачи:

- число операций: до `10^5`;
- ключи: целые числа по модулю не больше `10^9`.

## Формат ввода

В первой строке дано число операций `n`.

Далее идут `n` строк вида:

```text
command value
```

где `command` - одна из команд `insert`, `delete`, `exists`, `next`, `prev`.

## Формат вывода

Для каждой команды `exists`, `next` и `prev` нужно вывести ответ в отдельной строке:

- `true` или `false` для `exists`;
- число или `none` для `next` и `prev`.

## Пример

Ввод:

```text
10
insert 2
insert 5
insert 3
exists 2
exists 4
next 4
prev 4
delete 5
next 4
prev 4
```

Вывод:

```text
true
false
5
3
none
3
```

## Где писать код

Основное место для работы:

- [src/splay_set.cpp](src/splay_set.cpp)

Публичный интерфейс:

- [include/splay_set.hpp](include/splay_set.hpp)

Консольное решение задачи:

- [src/main.cpp](src/main.cpp)


## Как запустить

Рекомендуется проверять проект под Linux или в WSL.

Важно: не используйте один и тот же каталог сборки одновременно из Windows и из WSL. Если собираете под WSL, создавайте отдельные каталоги, например `build-linux` и `build-asan-linux`.

### Сборка

```bash
cmake -S . -B build
cmake --build build
```

### Обычные тесты

```bash
ctest --test-dir build --output-on-failure -LE performance
```

Или так:

```bash
cmake --build build --target check
```

### Нагрузочные тесты

```bash
ctest --test-dir build --output-on-failure -L performance
```

Или так:

```bash
cmake --build build --target perf
```

У performance-тестов есть таймауты на уровне CTest, поэтому слишком медленная реализация будет падать не только по неправильному ответу, но и по времени.

### Все тесты сразу

```bash
ctest --test-dir build --output-on-failure
```

### Запуск консольной программы руками

```bash
cmake --build build --target splay_set_cli
./build/splay_set_cli < input.txt
```

## Проверка памяти

### Санитайзеры

```bash
cmake -S . -B build-asan -DSPLAY_SET_ENABLE_SANITIZERS=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

По умолчанию включаются `address,undefined`.
При необходимости можно выбрать конкретный набор:

```bash
cmake -S . -B build-asan -DSPLAY_SET_ENABLE_SANITIZERS=ON -DSPLAY_SET_SANITIZER_KIND=address
cmake -S . -B build-usan -DSPLAY_SET_ENABLE_SANITIZERS=ON -DSPLAY_SET_SANITIZER_KIND=undefined
```

### Valgrind

Если `valgrind` установлен, можно запустить:

```bash
cmake -S . -B build
cmake --build build
cmake --build build --target memcheck
```

Если `valgrind` еще не установлен:

```bash
sudo apt update
sudo apt install -y valgrind
```

### Clang-Tidy

Если `clang-tidy` установлен, можно включить дополнительную статическую проверку:

```bash
cmake -S . -B build-tidy -DSPLAY_SET_ENABLE_CLANG_TIDY=ON
cmake --build build-tidy
```

## Что есть в репозитории

- [src/splay_set.cpp](src/splay_set.cpp) - реализация структуры;
- [src/main.cpp](src/main.cpp) - решение задачи в формате из условия;
- [tests/test_splay_set.cpp](tests/test_splay_set.cpp) - базовые тесты на класс;
- [tests/test_reference_model.cpp](tests/test_reference_model.cpp) - сравнение поведения со `std::set`;
- [tests/test_main_cli.cpp](tests/test_main_cli.cpp) - тесты консольного решения;
- [tests/test_performance.cpp](tests/test_performance.cpp) - нагрузочные тесты на API;
- [tests/test_main_cli_performance.cpp](tests/test_main_cli_performance.cpp) - нагрузочные тесты на ввод-вывод.

## Коротко

Минимальный сценарий проверки такой:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure -LE performance
```

А для полной проверки перед сдачей:

```bash
cmake -S . -B build-asan -DSPLAY_SET_ENABLE_SANITIZERS=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
cmake -S . -B build
cmake --build build
cmake --build build --target memcheck
```
