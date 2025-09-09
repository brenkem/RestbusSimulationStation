#include <stdio.h>
#include <string.h>
#include <sys/msg.h>
#include <linux/can/bcm.h>
#include "lib.h"
#define MAXLEN 300      // str length for ipc message
#define CANID_DELIM '#'
#define DATA_SEPERATOR '.'

int check_data(int i, int frlen, char frame_str[]);	// check if hex or '.' and (hh)*n

int main(int cnt, char * list[])
{
key_t key;
int msqid;
struct IPCmsg {
	long type;
	int required_mtu;
	struct FDhead {        // CAN-FD
		struct bcm_msg_head msg_head;
		struct canfd_frame frame;
	} fd_msg;
} ipc_msg;


int i, frlen, num;
char frcmd;
unsigned long sec, usec;
char tmp[MAXLEN];
char frame_str[MAXLEN];

FILE *save=NULL;
char savefile[60]="/var/www/html/restbus_can/data/frames_";

// ckeck interface
num=list[1][strlen(list[1])-1]; // last char
if( (list[1][0] == 'c') && (list[1][1] == 'a') && (list[1][2] == 'n') && (num >= 48) && (57 >= num) ) {
	num = num-'0';
}
else {
	printf("Error in Interface: use can{0-9}. The interface has to end with a number!\n");
	return 2;
}
ipc_msg.type=num+10;	// define can interface

if (cnt != 3) {
	printf("Usage: %s can{0-9} {w,a}, to write or add data to the log file (/var/www/html/restbus_can/data/frames_%s.txt)\n", list[0], list[1]);
	return 1;
}

if( list[2][0] != 'w' && list[2][0] != 'a') {
	printf("Error in file code: use {w,a}, to specify if data will be add or writen(delete content) to file!\n");
	return 3;
}

key = ftok("/home/restbus/can", 1871);	// create CAN key
msqid = msgget(key, 0666 | IPC_CREAT);	// setup ipc

// set up savefile and put header in
sprintf(savefile, "%s%s.txt",savefile, list[1]);
if (list[2][0] == 'w') {
	save = fopen(savefile, "w");
	if (save == NULL) { fprintf(stderr, "Error in %s while opening file. (%s)\n", list[0], savefile); return 1; }
	fprintf(save, "RestbusSimulationStation:framelist;v0.1\n");
	fclose(save);
}

printf("Please enter commando for %s: <cmd> <sec> <usec> <frame>\n", list[1]);
while (1)
{
	frcmd = 0;
	sec=0;
	usec=0;
	frame_str[0]='\0';
	memset(&ipc_msg.fd_msg, 0, sizeof(struct FDhead)); // clear memory of fd_msg

	fgets(tmp, MAXLEN, stdin);	// read commando
	sscanf(tmp, "%c %lu %lu %s", &frcmd, &sec, &usec, frame_str);	// split commando into parameters

	if (frame_str[0] == CANID_DELIM) {
		printf("ERROR: Usage: <S|A|U|D> <0..sec> <0..usec> <ID#{{#<flags><data>},<data>}>\n");
		continue;
	}

	if (tmp[1] != ' ') {	// space after frcmd
		printf("ERROR: Usage: <S|A|U|D> <0..sec> <0..usec> <ID#{{#<flags><data>},<data>}>\n");
		continue;
	}

	// check frame
	frlen=strlen(frame_str);
	if (frlen < 4) {	// 001#
		printf("ERROR: Usage of frame: <ID#{{#<flags><data>},<data>}>\n");
		continue;
	}

	for(i=0; i<frlen; i++) {
		if (frame_str[i] == CANID_DELIM) { break; }
	}

	if(i == frlen) {
		printf("ERROR: Usage of frame: delimit ID with '#' for STD-CAN or '##' for CAN-FD\n");
		continue;
	} else if( !((i==3) || (i==8)) ) {
		printf("ERROR: Usage of ID(hex): standard(3 digits): 001, extended(8 digits): 01234567\n");
		continue;
	}

	i++;
	if(frame_str[i] == CANID_DELIM) {	// CAN-FD
		i++;
		if( (frame_str[i] < 48) || (frame_str[i] > 51) || (frame_str[i] == 0) ) { // flag e= {0,1,2,3,'\0'} // ascii
			printf("ERROR: Usage of FD-FLAG: <ID>##{0,1,2,3}<data>\n");
			continue;
		}
		i++;
		if(check_data(i, frlen, frame_str)) {	// check hex + '.'
			//error
			continue;
		}

	} else { // Classical CAN
		if(check_data(i, frlen, frame_str)) {	// check hex + '.'
			//error
			continue;
		}
	}

	// parse CAN frame
	ipc_msg.required_mtu = parse_canframe(frame_str, &ipc_msg.fd_msg.frame);
	if (!ipc_msg.required_mtu){
		fprintf(stderr, "\nWrong CAN-frame format! Please check documentation!\n\n");
		continue;
	}

	ipc_msg.fd_msg.msg_head.ival2.tv_sec=sec;
	ipc_msg.fd_msg.msg_head.ival2.tv_usec=usec;

	switch (frcmd) {
	case 'S': case 's':
		ipc_msg.fd_msg.msg_head.opcode = TX_SEND;
		printf("send frame: ");
		break;
	case 'A': case 'a':
		ipc_msg.fd_msg.msg_head.opcode = TX_SETUP;
		ipc_msg.fd_msg.msg_head.flags |= SETTIMER | STARTTIMER;
		printf("add frame: ");
		break;
	case 'U': case 'u':
		ipc_msg.fd_msg.msg_head.opcode = TX_SETUP;
		ipc_msg.fd_msg.msg_head.flags  = 0;
		printf("update frame: ");
		break;
	case 'D': case 'd':
		ipc_msg.fd_msg.msg_head.opcode = TX_DELETE;
		printf("delete frame: ");
		break;
	case 'T': case 't':
		ipc_msg.fd_msg.msg_head.opcode = TX_SETUP;
		ipc_msg.fd_msg.msg_head.flags  = SETTIMER|TX_CP_CAN_ID;
		printf("update timing: ");
		break;
/*	case 'R': case 'r':
		break;
	case 'F': case 'f':
		break;
	case 'X': case 'x':
		break;*/
	default:
//		printf("ERROR: Usage of cmd: <S|A|U|T|D>.\n"); //R|F|X>.\n");
		printf("ERROR: Usage of cmd: <S|A|U|D>.\n"); //R|F|X>.\n");
		continue;
	}

	msgsnd(msqid, &ipc_msg, sizeof(struct IPCmsg), 0);	// send ipc message
	printf("%s", tmp);

// save buf to savefile
save = fopen(savefile, "a");
if (save == NULL) { fprintf(stderr, "Error while opening file to adding data."); return 1; }
	fprintf(save, "%s", tmp);
	fclose(save);
}

return 0;
}

int check_data(int i, int frlen, char frame_str[])	// check if hex or '.' and (hh)*n
{
char c;

for(; i<frlen; i++) {
	if (frame_str[i] == DATA_SEPERATOR) { i++; }
	c=frame_str[i];
	if ( !(((c >= '0') && (c <= '9')) || ((c >= 'A') && (c <= 'F')) || ((c >= 'a') && (c <= 'f'))) ) {      //0-9, A-Z$
		printf("ERROR in data: Please use <flag if CAN FD>hh*n (with h={0-9,A-Z,a-z}\n");
		return 1;
	}
	if (frame_str[i] == DATA_SEPERATOR) { i++; }
	i++;
	c=frame_str[i];
	if ( !(((c >= '0') && (c <= '9')) || ((c >= 'A') && (c <= 'F')) || ((c >= 'a') && (c <= 'f'))) ) {      //0-9, A-Z$
		printf("ERROR in data: Please use <flag if CAN FD>hh *n (with h={0-9,A-Z,a-z}\n");
		return 1;
	}
}

return 0;
}
