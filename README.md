# lab3

리눅스 프로그래밍 실습 프로그램을 요구사항별 폴더에 정리한다.

## 실습 목록

| 폴더 | 내용 |
| --- | --- |
| [02-thread-basics](02-thread-basics/) | `pthread_create`와 `pthread_join`으로 구간 합을 나누어 계산한다. |

## 실행 방법

각 실습 폴더에서 컴파일하고 실행한다.

```bash
gcc -std=c11 -Wall -Wextra -pthread thread_basics.c -o thread_basics
./thread_basics
```
