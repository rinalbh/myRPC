CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=gnu99

all: myRPC-server myRPC-client

myRPC-server: src/server.c src/common.h
	$(CC) $(CFLAGS) src/server.c -o myRPC-server

myRPC-client: src/client.c src/common.h
	$(CC) $(CFLAGS) src/client.c -o myRPC-client

clean:
	rm -f myRPC-server myRPC-client *.deb
	rm -rf debian/myrpc-server debian/myrpc-client

deb: all
	mkdir -p debian/myrpc-server/usr/bin debian/myrpc-server/etc/myRPC debian/myrpc-server/DEBIAN
	mkdir -p debian/myrpc-client/usr/bin debian/myrpc-client/DEBIAN
	cp myRPC-server debian/myrpc-server/usr/bin/
	cp myRPC-client debian/myrpc-client/usr/bin/
	cp config/* debian/myrpc-server/etc/myRPC/
	echo "Package: myrpc-server\nVersion: 1.0\nArchitecture: amd64\nMaintainer: Student\nDescription: RPC Server" > debian/myrpc-server/DEBIAN/control
	echo "Package: myrpc-client\nVersion: 1.0\nArchitecture: amd64\nMaintainer: Student\nDescription: RPC Client" > debian/myrpc-client/DEBIAN/control
	dpkg-deb --build debian/myrpc-server
	dpkg-deb --build debian/myrpc-client
	mv debian/*.deb .