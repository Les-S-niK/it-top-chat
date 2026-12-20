# `it-top-chat`

Проект представляет собой консольный чат в LAN
(UDP-обнаружение узлов + TCP-обмен личными сообщениями)
Использует собственный текстовый протокол `ITTOP` поверх TCP/UDP

---

## 1. Сборка и запуск

### Поддерживаемые ОС и требования

- **ОС:** Linux (используются POSIX/BSD-сокеты)
- **Компилятор:** GCC 14+ или Clang 18+ с поддержкой C++23.
- **Система сборки:** CMake >= 3.15.
- **Дополнительные библиотеки:** не требуются.

### Сборка

```bash
cmake -S . -B build
cmake --build build -j
```

### Аргументы запуска

```bash
./build/it-top-chat [user_id] [nickname] [host] [broadcast_addr] [port]
```

#### Аргумент | По умолчанию | Описание

`user_id` `1205` Персональный идентификатор (`<Курс><Группа><Номер>`)
`nickname` `Nikita` Имя отправителя. (символ `\|` запрещён)
`host` `0.0.0.0` Локальный IP для привязки TCP-сервера и UDP-слушателя.
`broadcast_addr` `255.255.255.255` Широковещательный адрес сети.
`port` `49500` Порт для UDP и TCP. Стандартизировано использование `49500`

Пример запуска в локальной сети:

```bash
./build/it-top-chat 1205 Ivan 0.0.0.0 192.168.0.255 49500
```

### Консольные команды

- `/list` -- вывести список активных пользователей в LAN.
- `/msg <ID> <текст>` -- отправить личное сообщение `<текст>` пользователю с `<ID>`.
  (символ `\n` запрещён).
- `/exit` -- рассылка UDP-пакета `BYE`, остановка всех потоков и выход.

---

## 2. Описание архитектуры и классов

Архитектура разделена на 4 слоя:

1. системные сокеты
2. сетевые обёртки протоколов
3. протокол/данные
4. управляющий слой.

### 2.1. Слой сокетов

- **`BaseSocket<SockAddrT, SockDataT>`** (`network/sockets/base_socket.hpp`)
  Базовый RAII-владелец файлового дескриптора.
  Благодаря шаблонным параметрам в теории может работать с IPv4/6.

- **`BaseTcpSocket<SockAddrT, SockDataT>`** (`network/sockets/tcp/base_socket.hpp`)
  Наследник `BaseSocket`.
  Реализует специфичные для `SOCK_STREAM` сокетов операции.

- **`BaseUdpSocket<SockAddrT, SockDataT>`** (`network/sockets/udp/base_socket.hpp`)
  Наследник `BaseSocket`.
  Реализует специфичные для `SOCK_DGRAM` сокетов операции.

- **`TcpSocket4` / `UdpSocket4`** (`network/sockets/tcp/socket4.hpp`, `.../udp/socket4.hpp`)
  Конкретные классы для IPv4 (`AF_INET`, `SOCK_STREAM` / `SOCK_DGRAM`).
  `static create()` создаёт сокет и сразу выставляет `SO_RCVTIMEO = 250 ms`.

- **`SockAddr4`** (`network/sockets/sockaddrs/sockaddr4.hpp`)
  Обёртка над `sockaddr_in`.

- **`SocketData4`**
  Хранит пару `(fd_t, SockAddr4)` для принятого соединения.

- **Концепты и утилиты** (`sockaddr.hpp`, `socket.hpp`)
  - `SockAddr`, `SocketData`, `TcpSocket`, `UdpSocket` -- статические проверки интерфейсов.
  - `createSockAddr<SockAddrT>(family, host, port)` -- заполнение адреса.

- **`enum class SocketErrors`** (`socket_errors.hpp`)
  Коды ошибок для сокетов.

### 2.2. Сетевые обёртки

- **`TcpServer<SockAddrT, SockDataT, SockT>`** (`network/tcp/server.hpp`)
  приём входящих TCP-соединений, разбор пакетов, отправка `ACK`.

- **`TcpClient<SockAddrT, SockDataT, SockT, PrAddrSize>`** (`network/tcp/client.hpp`)
  соединение с другими хостами, отправка TCP `ITTOP`-пакетов.

- **`UdpBroadcaster<SockAddrT, SockDataT, SockT>`** (`network/udp/broadcaster.hpp`)
  создаёт UDP-сокет и включает `SO_BROADCAST`. Используется для постоянной
  отправки HELLO с интервалом, а также для единовременной отправки BYE.

- **`UdpListener<SockAddrT, SockDataT, SockT>`** (`network/udp/listener.hpp`)
  Слушает LAN на HELLO / BYE пакеты, под мьютексом записывает в таблицу пользователей
  обновлённые данные о клиентах в сети.
  На HELLO обновляет/создаёт запись. На BYE удаляет её.

### 2.3. Протокол и данные

- **`Header`**: `version = 1`, `command_type`.
- **`Sender`**: `id`, `nickname`.
- **`Payload`**: хранит `Sender` и `string _message`
- **`Packet`**:
  `signature = "ITTOP"`,
  `delimeter = '|'`,
  `Types` (`HELLO`, `BYE`, `ACK`, `MSG`).
  Сам `Packet` может сериализовывать себя в строку через `toString`,
  парсить строки через `parse()`, а также, в любой момент позволяет вызвать `validate`
  для валидирования своего содержимого.

- **`ActiveUser<PrAddrSize>`**:
  `nickname`, `praddr` ( массив с байтами адреса ), `time_point last_seen`
- **`ActiveUsers<PrAddrSize>`**:
  содержит unordered_map с пользователями в формате { string: ActiveUser }.
  unordered_map находится под обёрткой в виде специального Mutex, написанным самостоятельно,
  который не позволяет получить доступ к таблице без вызова `lock()`.
- **`utils::Mutex<T>`**:
  обёртка над `std::mutex` и `T`.
  `lock()` возвращает RAII-объект `Guard` с `std::scoped_lock`.
- **`numbers.hpp`**: укороченные alias-ы для численных типов.

### 2.4. Управляющий слой

- **`ChatManager4`** (`manager.hpp`)
  - Инкапсулирует запуск и остановку всех сетевых компонентов.

- **`main.cpp`**
  - Разбор аргументов CLI, валидация `nickname`.
  - Создание и запуск `ChatManager4`.
  - Дополнительный 4-й рабочий поток (`std::jthread`) — `deleteInactiveUsers`:
    удаляет из `ActiveUsers` записи с `last_seen` старше 10 секунд.
  - Главный цикл чтения команд из `std::cin` (`/list`, `/msg`, `/exit`).
  - При выходе: остановка потока очистки, отправка `BYE`, вызов `stop()` у ChatManager4.

---

## 3. Описание применённых приёмов программирования

### 3.1. RAII и управление ресурсами

- **Сокеты:** `BaseSocket` захватывает `fd_t` в конструкторе
  и освобождает в `~BaseSocket()` (`shutdown` + `close`).
- **Потоки:** используются `std::jthread` с авто-join в деструкторе.
- **Мьютексы:** `utils::Mutex<T>::Guard` удерживает `std::scoped_lock`, обеспечивает
  доступ к ресурсу только через `lock()`.
- **Компоненты менеджера:** хранятся в `std::unique_ptr`.
  ( Из-за std::atomic_bool невозможно перемещать объект, так что unique_ptr )

### 3.2. Многопоточность и синхронизация

- В программе работают минимум 5 потоков:
  1. Главный поток (консольный ввод/вывод, команды).
  2. Поток `UdpBroadcaster` (рассылка `HELLO` каждые 3 секунды).
  3. Поток `UdpListener` (приём UDP-пакетов и обновление таблицы).
  4. Поток `TcpServer` (приём TCP-подключений и обработка сообщений).
  5. Поток очистки неактивных пользователей (`deleteInactiveUsers`).
- Доступ к общей таблице `ActiveUsers` синхронизирован через `utils::Mutex::lock()`.
- Флаг завершения — `std::atomic<bool> _running`.

### 3.3. Парсинг и валидация входящих строк

- Для первичного разбиения и валидации используется `std::regex`.
  Регулярное выражение разбивает строку на части,
  после чего возможна вторичная валидация на наличие `\n` у
  `Packet::validate()` проверяет пакет через `parse(toString())`.
- В `main` дополнительно валидируются пользовательский ввод: `nickname`
  (не `empty()`, без `|`) и текст сообщения (без `\n`).

### 3.4. Разблокировка `recvfrom` и `accept` при выходе

- Для всех создаваемых сокетов (`TcpSocket4`, `UdpSocket4`) при выставляется `SO_RCVTIMEO`.
- В `BaseTcpSocket::acceptSock`, `recvBuffer` и `BaseUdpSocket::recvFrom`
  ошибка `EAGAIN`/`EWOULDBLOCK` преобразуется в `SocketErrors::WouldBlock`.
- Циклы в `UdpListener::run` и `TcpServer::run` проверяют `running.load()` на
  каждой итерации, а `WouldBlock` трактуют как `continue` -- таким образом,
  происходит повторная проверка `running.load()`.
- Поток `UdpBroadcaster` после отправки спит `interval` секунд.
  завершение произойдёт после `sleep_for`.
- После выхода из `main` деструктор `ChatManager4` вызывает `stop()`, затем
  `~jthread()` выполняет `join()` для всех потоков.

---

## 4. Схема взаимодействия потоков и протоколов

### 4.1. Текстовое описание

1. При старте `ChatManager4::start()` поднимает 3 потока:
   `UdpBroadcaster` начинает каждые 3 секунды широковещательно слать `HELLO`.
   `UdpListener` слушает `49500/UDP` и при получении чужого `HELLO` записывает
   IP отправителя и никнейм в `ActiveUsers`.
   `TcpServer` слушает `49500/TCP`.
2. Главный поток дополнительно запускает поток очистки,
   который раз удаляет записи с `last_seen` старше 10 секунд.
3. Команда `/list` читает `ActiveUsers` под мьютексом и выводит список.
4. Команда `/msg <ID> <text>` создаёт `TcpClient`,
   находит IP по `<ID>` в `ActiveUsers`, устанавливает TCP-соединение,
   отправляет `MSG` с завершающим `\n`, ждёт и печатает `ACK`.
5. На принимающей стороне `TcpServer` читает строку, парсит `Packet`,
   печатает текст сообщения и отправляет обратно `ACK` с данными получателя.
6. При `/exit` главный поток останавливает поток очистки,
   однократно отправляет `BYE` через `UdpBroadcaster::sendOnce`,
   вызывает `manager.stop()` (сбрасывает `_running`),
   после чего `jthread`-деструкторы корректно завершают все рабочие потоки
   в пределах таймаута `SO_RCVTIMEO`.
