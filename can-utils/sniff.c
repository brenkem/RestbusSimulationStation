#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <ctype.h>
#include <libgen.h>
#include <time.h>
#include <errno.h>

#include <sys/time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/uio.h>
#include <net/if.h>

#include <linux/can.h>
#include <linux/can/raw.h>
#include <linux/sockios.h>

#include "terminal.h"
#include "lib.h"


#define MAXFRAMES 200 /* max. number of CAN frames that can be saved to show on the cmdline */
#define MAXSOCK 16    /* max. number of CAN interfaces given on the cmdline */
#define MAXIFNAMES 30 /* size of receive name index to omit ioctls */
#define MAXCOL 6      /* number of different colors for colorized output */
#define LOOP 200      /* lopptime for display in ms, default 200ms */
#define ANYDEV "any"  /* name of interface to receive from any CAN interface */
#define ANL "\r\n"    /* newline in ASC mode */
#define STARTLINESTR "XX      time  intf I/O B E  IDh  DLC  data ... "

#define SILENT_INI 42 /* detect user setting on commandline */
#define SILENT_OFF 0  /* no silent mode */
#define SILENT_ANI 1  /* silent mode with animation */
#define SILENT_ON  2  /* silent mode (completely silent) */

#define BOLD    ATTBOLD
#define RED     ATTBOLD FGRED
#define GREEN   ATTBOLD FGGREEN
#define YELLOW  ATTBOLD FGYELLOW
#define BLUE    ATTBOLD FGBLUE
#define MAGENTA ATTBOLD FGMAGENTA
#define CYAN    ATTBOLD FGCYAN

const char col_on [MAXCOL][19] = {BLUE, RED, GREEN, BOLD, MAGENTA, CYAN};
const char col_off [] = ATTRESET;

static char *cmdlinename[MAXSOCK];
static __u32 dropcnt[MAXSOCK];
static char devname[MAXIFNAMES][IFNAMSIZ+1];
static int  dindex[MAXIFNAMES];
static int  max_devname_len; /* to prevent frazzled device name output */
const int canfd_on = 1;

struct snif {
	int idx;
	int msg_flags;
	struct timeval lasttime;
	struct timeval currenttime;
	struct canfd_frame frame;
} sniftab[MAXFRAMES];

int check_newframe(struct canfd_frame frame, struct timeval frame_tv)
{
int i=0;

        while (sniftab[i].frame.can_id != 0) {

                if( sniftab[i].frame.can_id == frame.can_id) {
			// update frame data
			sniftab[i].frame=frame;
			sniftab[i].lasttime=sniftab[i].currenttime;
			sniftab[i].currenttime=frame_tv;
			return 0;	//  known frame
		}
        i++;
        }

return 1;	// unknown frame
}

#define MAXANI 4
const char anichar[MAXANI] = {'|', '/', '-', '\\'};
const char extra_m_info[4][4] = {"- -", "B -", "- E", "B E"};

extern int optind, opterr, optopt;

static volatile int running = 1;

void print_usage(char *prg)
{
	fprintf(stderr, "\nUsage: %s [options] <CAN interface>\n", prg);
	fprintf(stderr, "  (use CTRL-C to terminate %s)\n\n", prg);
	fprintf(stderr, "Options: -t <type>   (timestamp: (a)bsolute/(d)elta/(z)ero/(A)bsolute w date)\n");
	fprintf(stderr, "         -c          (increment color mode level)\n");
	fprintf(stderr, "         -i          (binary output - may exceed 80 chars/line)\n");
	fprintf(stderr, "         -a          (enable additional ASCII output)\n");
	fprintf(stderr, "         -S          (swap byte order in printed CAN data[] - marked with '%c' )\n", SWAP_DELIMITER);
	fprintf(stderr, "         -s <level>  (silent mode - %d: off (default) %d: animation %d: silent)\n", SILENT_OFF, SILENT_ANI, SILENT_ON);
	fprintf(stderr, "         -e          (dump CAN error frames in human-readable format)\n");
	fprintf(stderr, "         -l <loop>   (set loop time for display, default 200ms)\n");
	fprintf(stderr, "         -n <count>  (terminate after receiption of <count> CAN frames)\n");
	fprintf(stderr, "         -x          (print extra message infos, rx/tx brs esi)\n");
	fprintf(stderr, "\n");
}

void sigterm(int signo)
{
	running = 0;
}

int idx2dindex(int ifidx, int socket) {

	int i;
	struct ifreq ifr;

	for (i=0; i < MAXIFNAMES; i++) {
		if (dindex[i] == ifidx)
			return i;
	}

	/* create new interface index cache entry */
	/* remove index cache zombies first */
	for (i=0; i < MAXIFNAMES; i++) {
	if (dindex[i]) {
			ifr.ifr_ifindex = dindex[i];
			if (ioctl(socket, SIOCGIFNAME, &ifr) < 0)
				dindex[i] = 0;
		}
	}

	for (i=0; i < MAXIFNAMES; i++)
		if (!dindex[i]) /* free entry */
			break;

	if (i == MAXIFNAMES) {
		fprintf(stderr, "Interface index cache only supports %d interfaces.\n",
		       MAXIFNAMES);
		exit(1);
	}

	dindex[i] = ifidx;

	ifr.ifr_ifindex = ifidx;
	if (ioctl(socket, SIOCGIFNAME, &ifr) < 0)
		perror("SIOCGIFNAME");

	if (max_devname_len < strlen(ifr.ifr_name))
		max_devname_len = strlen(ifr.ifr_name);

	strcpy(devname[i], ifr.ifr_name);

#ifdef DEBUG
	printf("new index %d (%s)\n", i, devname[i]);
#endif

	return i;
}

int main(int argc, char **argv)
{
	fd_set rdfs;
	int s[MAXSOCK];
	char startline[80];
	unsigned char timestamp = 0;
	unsigned char extra_msg_info = 0;
	unsigned char silent = SILENT_INI;
	unsigned char silentani = 0;
	unsigned char color = 0;
	unsigned char view = 0;
	int count = 0;
	int opt;
	int currmax;
	unsigned int frame_count=0;
	char *ptr, *nptr;
	struct sockaddr_can addr;
	char ctrlmsg[CMSG_SPACE(sizeof(struct timeval)) + CMSG_SPACE(sizeof(__u32))];
	struct iovec iov;
	struct msghdr msg;
	struct cmsghdr *cmsg;
	struct canfd_frame frame;
	int nbytes, i, maxdlen, j=0, k;
	struct ifreq ifr;
	struct timeval frame_tv, tv, start_tv;
	long currcms = 0, lastcms = 0, loop = LOOP, diffsec, diffusec;

	signal(SIGTERM, sigterm);
//	signal(SIGHUP, sigterm);
//	signal(SIGINT, sigterm);

	while ((opt = getopt(argc, argv, "t:ciaSes:xn:l:?:h")) != -1) {
		switch (opt) {
		case 't':
                        timestamp = optarg[0];
			if ((timestamp != 'a') && (timestamp != 'A') && (timestamp != 'd') && (timestamp != 'z')) {
                                fprintf(stderr, "%s: unknown timestamp mode '%c' - ignored\n",
                                       basename(argv[0]), optarg[0]);
				timestamp = 0;
			}
			break;

		case 'c':
			color++;
			break;

		case 'i':
			view |= CANLIB_VIEW_BINARY;
			break;

		case 'a':
			view |= CANLIB_VIEW_ASCII;
			break;

		case 'S':
			view |= CANLIB_VIEW_SWAP;
			break;

		case 'e':
			view |= CANLIB_VIEW_ERROR;
			break;

		case 's':
			silent = atoi(optarg);
			if (silent > SILENT_ON) {
				print_usage(basename(argv[0]));
				exit(1);
			}
			break;

		case 'x':
			extra_msg_info = 1;
			break;

		case 'l':
			//sscanf(optarg, "%ld", &loop);
			loop = atol(optarg);
			if (loop < 1) {
				print_usage(basename(argv[0]));
				exit(1);
			}
			break;

		case 'n':
			count = atoi(optarg);
			if (count < 1) {
				print_usage(basename(argv[0]));
				exit(1);
			}
			break;

		default:	// ?,h
			print_usage(basename(argv[0]));
			exit(1);
			break;
		}
	}

	if (optind == argc) {
		print_usage(basename(argv[0]));
		exit(0);
	}

	if (silent == SILENT_INI) {
		silent = SILENT_OFF; /* default output */
	}

	currmax = argc - optind; /* find real number of CAN devices */

	if (currmax > MAXSOCK) {
		fprintf(stderr, "More than %d CAN devices given on commandline!\n", MAXSOCK);
		return 1;
	}

	for (i=0; i < currmax; i++) {

		ptr = argv[optind+i];
		nptr = strchr(ptr, ',');
#ifdef DEBUG
		printf("open %d '%s'.\n", i, ptr);
#endif

		s[i] = socket(PF_CAN, SOCK_RAW, CAN_RAW);
		if (s[i] < 0) {
			perror("socket");
			return 1;
		}

		cmdlinename[i] = ptr; /* save pointer to cmdline name of this socket */

		if (nptr)
			nbytes = nptr - ptr;  /* interface name is up the first ',' */
		else
			nbytes = strlen(ptr); /* no ',' found => no filter definitions */

		if (nbytes >= IFNAMSIZ) {
			fprintf(stderr, "name of CAN device '%s' is too long!\n", ptr);
			return 1;
		}

		if (nbytes > max_devname_len)
			max_devname_len = nbytes; /* for nice printing */

		addr.can_family = AF_CAN;

		memset(&ifr.ifr_name, 0, sizeof(ifr.ifr_name));
		strncpy(ifr.ifr_name, ptr, nbytes);

#ifdef DEBUG
		printf("using interface name '%s'.\n", ifr.ifr_name);
#endif

		if (strcmp(ANYDEV, ifr.ifr_name)) {
			if (ioctl(s[i], SIOCGIFINDEX, &ifr) < 0) {
				perror("SIOCGIFINDEX");
				exit(1);
			}
			addr.can_ifindex = ifr.ifr_ifindex;
		} else
			addr.can_ifindex = 0; /* any can interface */

		/* try to switch the socket into CAN FD mode */
		setsockopt(s[i], SOL_CAN_RAW, CAN_RAW_FD_FRAMES, &canfd_on, sizeof(canfd_on));

		if (bind(s[i], (struct sockaddr *)&addr, sizeof(addr)) < 0) {
			perror("bind");
			return 1;
		}
	}

	/* these settings are static and can be held out of the hot path */
	iov.iov_base = &frame;
	msg.msg_name = &addr;
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	msg.msg_control = &ctrlmsg;

	gettimeofday(&start_tv, NULL);

	while (running) {

		FD_ZERO(&rdfs);
		for (i=0; i<currmax; i++)
			FD_SET(s[i], &rdfs);

		for (i=0; i<currmax; i++) {  /* check all CAN RAW sockets */

			if (FD_ISSET(s[i], &rdfs)) {

				int idx;

				/* these settings may be modified by recvmsg() */
				iov.iov_len = sizeof(frame);
				msg.msg_namelen = sizeof(addr);
				msg.msg_controllen = sizeof(ctrlmsg);
				msg.msg_flags = 0;

				nbytes = recvmsg(s[i], &msg, 0);
				if (nbytes < 0) {
					perror("read");
					return 1;
				}
				ioctl(s[i], SIOCGSTAMP, &frame_tv);	// get timestamp of frame

				if ((size_t)nbytes == CAN_MTU)
					maxdlen = CAN_MAX_DLEN;
				else if ((size_t)nbytes == CANFD_MTU)
					maxdlen = CANFD_MAX_DLEN;
				else {
					fprintf(stderr, "read: incomplete CAN frame\n");
					return 1;
				}

				if (count && (--count == 0))
					running = 0;

				for (cmsg = CMSG_FIRSTHDR(&msg); cmsg && (cmsg->cmsg_level == SOL_SOCKET); cmsg = CMSG_NXTHDR(&msg,cmsg)) {
					if (cmsg->cmsg_type == SO_TIMESTAMP)
						tv = *(struct timeval *)CMSG_DATA(cmsg);
					else if (cmsg->cmsg_type == SO_RXQ_OVFL)
						dropcnt[i] = *(__u32 *)CMSG_DATA(cmsg);
				}

				idx = idx2dindex(addr.can_ifindex, s[i]);
				/* once we detected a EFF frame indent SFF frames accordingly */
				if (frame.can_id & CAN_EFF_FLAG)
					view |= CANLIB_VIEW_INDENT_SFF;

				if( check_newframe(frame, frame_tv) ) {
					sniftab[j].idx=idx;
					sniftab[j].frame=frame;
					sniftab[j].msg_flags=msg.msg_flags;
					j++;
				}

				gettimeofday(&tv, NULL);
				currcms = (tv.tv_sec - start_tv.tv_sec) * 1000 + (tv.tv_usec / 1000);

				if (currcms - lastcms >= loop) {	// display frames after looptime
					lastcms = currcms;
					printf("%s%s", CLR_SCREEN, CSR_HOME);	// clear terminal and set cursor to home
					snprintf(startline, 79, "< sniff can # l=%ld ms >", loop);
					printf("%s%*s\n",STARTLINESTR, 79-(int)strlen(STARTLINESTR), startline);

					printf("%s", CSR_HOME);
					printf("%02d\n", frame_count++); /* rolling display update counter */
					frame_count %= 100;


					for(k=0; k<j; k++) {
						if (silent != SILENT_OFF){
							if (silent == SILENT_ANI) {
								printf("%c\b", anichar[silentani%=MAXANI]);
								silentani++;
							}
							goto out_fflush; /* no other output to stdout */
						}

						printf(" %s", (color>2)?col_on[sniftab[k].idx%MAXCOL]:"");

						switch (timestamp) {

						case 'a': /* absolute with timestamp */
							printf("(%010ld.%06ld) ", sniftab[k].currenttime.tv_sec, sniftab[k].currenttime.tv_usec);
							break;

						case 'A': /* absolute with date */
						{
							struct tm tm;
							char timestring[25];

							tm = *localtime(&sniftab[k].currenttime.tv_sec);
							strftime(timestring, 24, "%Y-%m-%d %H:%M:%S", &tm);
							printf("(%s.%06ld) ", timestring, sniftab[k].currenttime.tv_usec);
						}
						break;

						case 'd': /* delta */
						{
							diffsec  = sniftab[k].currenttime.tv_sec  - sniftab[k].lasttime.tv_sec;
							diffusec = sniftab[k].currenttime.tv_usec - sniftab[k].lasttime.tv_usec;
							if (diffusec < 0)
								diffsec--, diffusec += 1000000;

							if (diffsec < 0)
								diffsec = diffusec = 0;

							if (diffsec >= 100)
								diffsec = 999, diffusec = 999999;
							printf("(%03ld.%06ld)", diffsec, diffusec);
						}
						break;

						case 'z': /* starting with zero */
						{
							diffsec  = sniftab[k].currenttime.tv_sec  - start_tv.tv_sec;
							diffusec = sniftab[k].currenttime.tv_usec - start_tv.tv_usec;
							if (diffusec < 0)
								diffsec--, diffusec += 1000000;

							if (diffsec < 0)
								diffsec = diffusec = 0;

							if (diffsec >= 100)
								diffsec = 999, diffusec = 999999;
							printf("(%03ld.%06ld)", diffsec, diffusec);
						}
						break;

						default: /* no timestamp output */
						break;
						}

						printf(" %s", (color && (color<3))?col_on[sniftab[k].idx%MAXCOL]:"");
						printf("%*s", max_devname_len, devname[sniftab[k].idx]);

						if (extra_msg_info) {
							if (sniftab[k].msg_flags & MSG_DONTROUTE) {
								printf ("%s", col_on[2%MAXCOL]);	// always green
								printf ("  TX %s", extra_m_info[sniftab[k].frame.flags & 3]);
								printf("%s", col_off);
							} else {
								printf ("%s", col_on[1%MAXCOL]);	// always red
								printf ("  RX %s", extra_m_info[sniftab[k].frame.flags & 3]);
								printf("%s", col_off);
							}
						}

						printf("%s  ", (color==1)?col_off:"");

						fprint_long_canframe(stdout, &sniftab[k].frame, NULL, view, maxdlen);

						printf("%s", (color>1)?col_off:"");
						printf("\n");
					}
				}
			}

		out_fflush:
			fflush(stdout);
		}
	}

	for (i=0; i<currmax; i++)
		close(s[i]);

	return 0;
}
