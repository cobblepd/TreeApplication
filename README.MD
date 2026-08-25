# TreeApplication

## Сборка

В терминале с настроенным окружением Qt выполните:

```powershell
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
```

Если проект открыт в Qt Creator, можно использовать уже созданную им папку `build`.

## Запуск тестов

Запустить все зарегистрированные тесты:

```powershell
ctest --test-dir build --output-on-failure
```


В обычном PowerShell перед запуском может потребоваться добавить каталоги Qt и MinGW в
`PATH`. Терминал, открытый из Qt Creator, обычно уже содержит нужное окружение.
