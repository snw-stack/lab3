# lab3

리눅스 프로그래밍 실습 프로그램을 요구사항별 폴더에 정리한다.

## 실습 목록

| 폴더 | 내용 |
| --- | --- |
| [02-thread-basics](02-thread-basics/) | `pthread_create`와 `pthread_join`으로 구간 합을 나누어 계산한다. |
| [03-bounded-buffer](03-bounded-buffer/) | 생산자 2개와 소비자 2개가 조건변수로 제한 버퍼를 공유한다. |
| [04-alternating-threads](04-alternating-threads/) | 메인 쓰레드와 자식 쓰레드가 1초 간격으로 번갈아 메시지를 출력한다. |
| [05-socket-basics](05-socket-basics/) | TCP 클라이언트가 보낸 메시지를 서버가 그대로 돌려준다. |
| [06-multi-client-chat](06-multi-client-chat/) | 쓰레드로 여러 클라이언트를 처리하는 TCP 채팅 프로그램. |
| [07-http-cgi-server](07-http-cgi-server/) | TCP 소켓으로 GET·POST를 받고 CGI 프로그램을 실행하는 웹서버. |
| [08-gtk-gui](08-gtk-gui/) | GTK 창에서 입력값을 받아 버튼과 Enter 키로 인사말을 표시한다. |
| [09-gtk-file-editor](09-gtk-file-editor/) | GTK로 UTF-8 텍스트 파일을 열고 편집하고 저장한다. |

## 실행 방법

아래 명령은 저장소 루트에서 실행한다. 실행 파일은 `/tmp`에 만든다.

```bash
gcc -std=c11 -Wall -Wextra -pthread 02-thread-basics/thread_basics.c -o /tmp/lab3-thread-basics
/tmp/lab3-thread-basics
```

```bash
gcc -std=c11 -Wall -Wextra -pthread 03-bounded-buffer/bounded_buffer.c -o /tmp/lab3-bounded-buffer
/tmp/lab3-bounded-buffer
```

```bash
gcc -std=c11 -Wall -Wextra -pthread 04-alternating-threads/alternating_threads.c -o /tmp/lab3-alternating-threads
/tmp/lab3-alternating-threads 3
```

```bash
gcc -std=c11 -Wall -Wextra 05-socket-basics/tcp_server.c -o /tmp/lab3-tcp-server
gcc -std=c11 -Wall -Wextra 05-socket-basics/tcp_client.c -o /tmp/lab3-tcp-client
/tmp/lab3-tcp-server 18080
```

다른 터미널에서 실행한다.

```bash
/tmp/lab3-tcp-client 18080 "hello socket"
```

```bash
gcc -std=c11 -Wall -Wextra -pthread 06-multi-client-chat/chat_server.c -o /tmp/lab3-chat-server
gcc -std=c11 -Wall -Wextra 06-multi-client-chat/chat_client.c -o /tmp/lab3-chat-client
/tmp/lab3-chat-server 18081
```

다른 터미널 두 개 이상에서 `/tmp/lab3-chat-client 18081`을 실행한다. 한쪽에서 입력한 줄이 다른 클라이언트에 표시된다.

```bash
gcc -std=c11 -Wall -Wextra 07-http-cgi-server/http_server.c -o /tmp/lab3-http-server
gcc -std=c11 -Wall -Wextra 07-http-cgi-server/cgi_echo.c -o /tmp/lab3-cgi-echo
/tmp/lab3-http-server 18082 /tmp/lab3-cgi-echo
```

브라우저에서 `http://127.0.0.1:18082/`에 접속하거나 다른 터미널에서 다음 명령을 실행한다.

```bash
curl 'http://127.0.0.1:18082/cgi/echo?name=linux'
curl -d 'name=linux' 'http://127.0.0.1:18082/cgi/echo'
```

GTK 4와 PyGObject가 설치된 리눅스 데스크톱에서 실행한다.

```bash
python3 08-gtk-gui/hello_gui.py
```

GTK 4.10 이상과 PyGObject가 설치된 리눅스 데스크톱에서 실행한다.

```bash
python3 09-gtk-file-editor/file_editor.py
```
