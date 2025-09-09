#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <sys/msg.h>

// configtoupdater can0      840  1     4     1      0    1    0
// program         interface ID   order start length func enum init
int main(int cnt, char * list[])
{
key_t key;
int msqid;
int i=2;
char num;

struct IPCupdate {
  long type;
  uint32_t can_id;
  uint8_t order;
  uint16_t start;
  uint16_t length;
  uint16_t func;
  uint16_t enumb;
  uint8_t init;
} data;

if(cnt < 2) {
	fprintf(stderr, "USAGE: %s can{0-9} IPC_OFFSET\n", list[0]);
	return 1;
}

num=list[1][strlen(list[1])-1];	// last char
if( (list[1][0] == 'c') && (list[1][1] == 'a') && (list[1][2] == 'n') && (num >= 48) && (57 >= num) ) {
	num = num-'0';
} else {
	fprintf(stderr, "Error in Interface: use can{0-9}. The interface has to end with a number!\n");
	return 1;
}
data.type=num+30;

key = ftok("/home/restbus/can", 1871);
msqid = msgget(key, 0666 | IPC_CREAT);

// signaling to finish update data transmission
if ( cnt != 9 ) {
	data.order=2;
	msgsnd(msqid, &data, sizeof(struct IPCupdate), 0);
	return 0;
}

data.can_id=atoi(list[i++]);
data.order=atoi(list[i++]);
data.start=atoi(list[i++]);
data.length=atoi(list[i++]);
data.func=atoi(list[i++]);
data.enumb=atoi(list[i++]);
data.init=atoi(list[i++]);

// send message
msgsnd(msqid, &data, sizeof(struct IPCupdate), 0);

return 0;
}
