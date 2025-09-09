#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <net/if.h>
#include <sys/msg.h>
#include <sys/errno.h>
#include <sys/ioctl.h>
#include <linux/can/bcm.h>

#define IPC_FRAME_OFFSET 10	// offset to reveive CAN frames to canserver
#define IPC_REL_SERV_OFFSET 20	// offset up signal to start CAN communication (release canserver)

#define DEBUG

// read bcm_msg struct from ipc and send can frame to can bus
// serves only one can interface, every interface needs his own canserver process
int main(int argc, char **argv)
{
	int i, num;
	//can
	int s; // can bcm socket
	struct sockaddr_can addr;
	struct ifreq ifr;
	struct {	// Classical CAN
		struct bcm_msg_head msg_head;
		struct can_frame frame;
	} cc_msg;
	//ipc
	key_t key;
	int msqid;
	struct IPCmsg {
		long type;
		int required_mtu;
		struct {        // CAN-FD
        	        struct bcm_msg_head msg_head;
			struct canfd_frame frame;
		} fd_msg;
	} ipc_msg;

	extern int errno;

	// check parameterlist
	if(argc != 2) {
		fprintf(stderr,"USAGE: %s can{0-9}\n", argv[0]);
		return 1;
	}

	// check if interface is: can{0-9}
	num=argv[1][strlen(argv[1])-1]; // last char
	if( (argv[1][0] == 'c') && (argv[1][1] == 'a') && (argv[1][2] == 'n') && (num >= 48) && (57 >= num) ) {
		num = num-'0';
	}
	else {
		fprintf(stderr,"Error in Interface: USAGE: %s can{0-9}\n", argv[0]);
		return 1;
	}

	// init IPC
	key = ftok("/home/restbus/can", 1871);	// create CAN key
	msqid = msgget(key, 0666 | IPC_CREAT);

	// set up the CAN socket
	if((s = socket(PF_CAN, SOCK_DGRAM, CAN_BCM)) < 0) {
		perror("Error while opening CAN_BCM socket. (canserver)");
		return 1;
	}

	memset(&addr, 0, sizeof(addr));
	addr.can_family = PF_CAN;
	strcpy(ifr.ifr_name, argv[1]);
	ioctl(s, SIOCGIFINDEX, &ifr);
	addr.can_ifindex = ifr.ifr_ifindex;

	if(connect(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("Error in socket connect. (canserver)");
		return 2; }

printf("wait\n");

	// block running, till canupdater sends release
	if ( (msgrcv(msqid, &ipc_msg, sizeof(struct IPCmsg), num+IPC_REL_SERV_OFFSET, 0)) == -1 ) {
		perror("msgop: msgrcv failed");
	}

printf("send\n");

while(1) {
	// waiting to get ipc message
	msgrcv(msqid, &ipc_msg, sizeof(struct IPCmsg), num+IPC_FRAME_OFFSET, 0);	// get ipc message with the type=num+10	// 0 unvaild

	ipc_msg.fd_msg.msg_head.nframes = 1;
	ipc_msg.fd_msg.msg_head.can_id=ipc_msg.fd_msg.frame.can_id;

#ifdef DEBUG
	printf("MTU: %i\n", ipc_msg.required_mtu);

	printf("%s %lus %luus 0x%X dcl=%i\n",
		ifr.ifr_name,
		ipc_msg.fd_msg.msg_head.ival2.tv_sec,
		ipc_msg.fd_msg.msg_head.ival2.tv_usec,
		ipc_msg.fd_msg.msg_head.can_id,
		ipc_msg.fd_msg.frame.len);

	printf("data: ");
	for(i=0; i<ipc_msg.fd_msg.frame.len; i++) {
		printf("%02X", ipc_msg.fd_msg.frame.data[i]);
	}
	printf("\n");

	printf("HEAD:  ID: %03X, op: %i, fl: %i #: %i\n", ipc_msg.fd_msg.msg_head.can_id, ipc_msg.fd_msg.msg_head.opcode, ipc_msg.fd_msg.msg_head.flags, ipc_msg.fd_msg.msg_head.nframes);

#endif

	//check if a STANDARD_CAN or a CAN-FD frame has to be send...and do it
	if (ipc_msg.required_mtu > CAN_MTU) {
		// check if the frame fits into the CAN netdevice
		if (ioctl(s, SIOCGIFMTU, &ifr) < 0) { perror("SIOCGIFMTU"); return 1; }

		if (ifr.ifr_mtu != CANFD_MTU) {
			fprintf(stderr, "CAN interface ist not CAN FD capable. Please check settings!\n");
			continue;
		}

		ipc_msg.fd_msg.msg_head.flags |= CAN_FD_FRAME;

		// send,update,delete... fd frame
		sendto(s, &ipc_msg.fd_msg, sizeof(ipc_msg.fd_msg), 0, (struct sockaddr*)&addr, sizeof(addr));
	}
	else {
		memset(&cc_msg, 0, sizeof(cc_msg)); // clear mem of msg
		//change canfd_frame to can_frame (repack)
		//bcm
		cc_msg.msg_head = ipc_msg.fd_msg.msg_head;
		//can
		cc_msg.frame.can_id  = ipc_msg.fd_msg.frame.can_id;
		cc_msg.frame.can_dlc = ipc_msg.fd_msg.frame.len;

		for(i=0; i<cc_msg.frame.can_dlc; i++) {
			cc_msg.frame.data[i] = ipc_msg.fd_msg.frame.data[i];
		}

		// send,update,delete... cc frame
		sendto(s, &cc_msg, sizeof(cc_msg), 0, (struct sockaddr*)&addr, sizeof(addr));
	}
}

close(s);
return 0;
}
