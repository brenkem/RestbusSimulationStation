# compile function library
    rm -rf *.o *.so
    export C_INCLUDE_PATH=$C_INCLUDE_PATH:$(dirname $(pwd))
    gcc -c -Wall -Werror -fpic -o funclib.o funclib.c
    gcc -shared -o libfunc.so funclib.o
