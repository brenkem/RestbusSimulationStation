#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <net/if.h>
#include <unistd.h>
#include <sys/msg.h>
#include <sys/ioctl.h>
#include <sys/errno.h>
#include <linux/can/raw.h>
#include <linux/can/bcm.h>

#include "stdrss.c"
#include "funclib.h"

#define IPC_FRAME_OFFSET 10
#define IPC_REL_SERV_OFFSET 20
#define IPC_UPINST_OFFSET 30
#define IPC_INTI_OFFSET 40

//#define DEBUG

// Usage: <program> <interface=keyword> // can{0-9} interface has to end with a number!!!
int main(int cnt, char * list[])
{
	key_t key;
	int msqid, row=0, done=0, j=0, i=0, nbytes;
	char num;
	int s;
	struct sockaddr_can addr;
	struct ifreq ifr;
	const int canfd_on = 1;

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

	struct IPCmsg {
		long type;
		int required_mtu;
		struct {        // CAN-FD
			struct bcm_msg_head msg_head;
			struct canfd_frame frame;
		} fd_msg;
	} ipc_msg;

	extern int errno;

	// set up array to save update data
	struct IPCupdate (*update_ar);
	update_ar=malloc(sizeof(struct IPCupdate));

	if ( cnt < 2 ) {
		printf("Error in arguments. Unvoid number of arguments. ");
		printf("Please check source code for more informations!\n");
		return 1;
	}

	num=list[1][strlen(list[1])-1]; // last char
	if( (list[1][0] == 'c') && (list[1][1] == 'a') && (list[1][2] == 'n') && (num >= 48) && (57 >= num) ) {
	        num = num-'0';
	} else {
	        printf("Error in Interface: use can{0-9}. The interface has to end with a number!\n");
	        return 1;
	}

	key = ftok("/home/restbus/can", 1871);
	msqid = msgget(key, 0666 | IPC_CREAT);

	//waiting for update data
	while(1) {
		msgrcv(msqid, &data, sizeof(struct IPCupdate), num+IPC_UPINST_OFFSET, 0);
		if(data.order > 1) { break;} // last update data if order is greater 1 (only 0 and 1 valid)
		memcpy(&update_ar[row], &data, sizeof(struct IPCupdate));

#ifdef DEBUG
        printf("type: %ld \n", data.type);
	printf("ID: %u, order: %u, start: %u, length: %u, func: %u, enum: %u, init: %u\n",
		update_ar[row].can_id, update_ar[row].order, update_ar[row].start,
		update_ar[row].length, update_ar[row].func, update_ar[row].enumb,
		update_ar[row].init);
#endif

		row++;
		update_ar=realloc(update_ar, sizeof(struct IPCupdate) * (row+1)); // grow array
	}

#ifdef DEBUG
for(i=0; i<row; i++) {
        printf("ID: %u\n", update_ar[i].can_id);
}
printf("array size: %i\n", row);
#endif


	if( row == 0 ) { // nothing to update (static simulation)
		// send release for canserver
//printf("send release\n");

		ipc_msg.type=num+IPC_REL_SERV_OFFSET;
		if ( (msgsnd(msqid, &ipc_msg, sizeof(struct IPCmsg), 0)) ==-1 ) {
			printf("error: %i\n", errno);
			perror("msgop: msgsnd failed");
		}
		return 0;
	}

	// waiting for frames to initiate
	// every frame that is received here has to be intitiate
	while (1)
	{
		msgrcv(msqid, &ipc_msg, sizeof(struct IPCmsg), num+IPC_INTI_OFFSET, 0);
	        if ( !(ipc_msg.required_mtu) ) { break; } // last frame was reveiced

		// check frames for initialization
		for(i=0; i<row; i++)
		{

			if( (update_ar[i].can_id == ipc_msg.fd_msg.frame.can_id) && (update_ar[i].init)) {
#ifdef DEBUG
        printf("frame needs initialization (%zu)\n", update_ar[i].can_id);
        printf("calc func: %i\n", update_ar[i].func);
	for(j=0; j<ipc_msg.fd_msg.frame.len; j++) { printf("%02X ", ipc_msg.fd_msg.frame.data[j]); } printf("\n");
#endif

			// init frames
			// call extendable user function library to compute payload
			cpm(update_ar[i].func, update_ar[i].order, update_ar[i].start,
				update_ar[i].length, CAN_MTU, &(ipc_msg.fd_msg.frame) );

			for(j=0; j<ipc_msg.fd_msg.frame.len; j++) { printf("%02X ", ipc_msg.fd_msg.frame.data[j]); } printf("\n");

			// set can_id filter here (maybe later, if it is possible)

			// send initialised frames to canserver
			ipc_msg.type=num+IPC_FRAME_OFFSET;
			if ( (msgsnd(msqid, &ipc_msg, sizeof(struct IPCmsg), 0)) == -1 ) {       // send ipc message
				perror("msgop: msgsnd failed");
			}

		}
	}
}

	// open socket
	if((s = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) {
		perror("Error while opening socket");
		return 1;
	}
	//try to listen to CAN FD
	setsockopt(s, SOL_CAN_RAW, CAN_RAW_FD_FRAMES, &canfd_on, sizeof(canfd_on));

//	strcpy(ifr.ifr_name, "can0");
	strcpy(ifr.ifr_name, list[1]);
	ioctl(s, SIOCGIFINDEX, &ifr);
	addr.can_family  = PF_CAN;
	addr.can_ifindex = ifr.ifr_ifindex;

	if(bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("Error in socket bind");
		return 2;
	}

	// send release for canserver to start CAN comm.
	printf("send release\n");
	ipc_msg.type=num+IPC_REL_SERV_OFFSET;
	if ( (msgsnd(msqid, &ipc_msg, sizeof(struct IPCmsg), 0)) == -1 ) {
		printf("error: %i\n", errno);
		perror("msgop: msgsnd failed");
	}

	// listen to CAN bus and react to related frames (IDs)
	while(1) {

		nbytes = read(s, &ipc_msg.fd_msg.frame, CANFD_MTU);

		if ((size_t)nbytes != CAN_MTU && (size_t)nbytes != CANFD_MTU) {
			fprintf(stderr, "read: incomplete CAN frame\n");
			continue;
		}

		for(i=0; i<row; i++) {
			// check if received frame needs to be updated
			if( update_ar[i].can_id == ipc_msg.fd_msg.frame.can_id ) {

//printf("ID: %X, func: %i\n", ipc_msg.fd_msg.frame.can_id, update_ar[i].func);

				// update frame via user function
				cpm(update_ar[i].func, update_ar[i].order, update_ar[i].start,
					update_ar[i].length, nbytes, &(ipc_msg.fd_msg.frame) );
				done=1;
				continue;

			}
			if(done) { break; } // stop after last maching ID
		}
		done=0;

		// set BCM options to update the frame in the BCM
		ipc_msg.required_mtu=nbytes;
		ipc_msg.fd_msg.msg_head.opcode = TX_SETUP;
		ipc_msg.fd_msg.msg_head.flags  = 0;

		// send updated frame to canserver
		ipc_msg.type=num+IPC_FRAME_OFFSET;
		if ( (msgsnd(msqid, &ipc_msg, sizeof(struct IPCmsg), 0)) == -1 ) {
			perror("msgop: msgsnd failed");
		}
	}

	free(update_ar);
	close(s);

	return 0;
}
