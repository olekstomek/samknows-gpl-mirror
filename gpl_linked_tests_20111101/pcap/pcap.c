#include <pcap.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netinet/if_ether.h>
#include <fcntl.h>
#include <syslog.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/time.h>
#include <sys/types.h>
#include <signal.h>
#include <time.h>
#include <sys/stat.h>
#include <unistd.h>


#define SAMPLERATE (5)
#define SNAPLEN (60)
#define LOCKMODE (S_IRUSR|S_IWUSR|S_IRGRP|S_IROTH)

char LOCKFILE[500];
char* outfile = NULL;
char promdev[10];
char wandev[10];
int wififlag = 0;
//static char cellmacaddress[50];
char mac_part1[20], mac_part2[20];
char *WAP_MAC = NULL;
int PRINT_SCANNED_WAP = 0;
char *resultsfilename = NULL;

void clearpromiscousmode(char *promdev1);

void executecommand(char *command, char *str)
{
	FILE *fd;
	fd = popen(command, "r");
	if(fd)
	{
		fgets(str, 100, fd);

		pclose(fd);
	}
}
void daemonize(const char *cmd)
{
	int i, fd0, fd1, fd2;
	pid_t               pid;
	struct rlimit       rl;
	struct sigaction    sa;
	/*
	* Clear file creation mask.
	*/
	umask(0);

	/*
	* Get maximum number of file descriptors.
	*/
	if (getrlimit(RLIMIT_NOFILE, &rl) < 0)
	{
		fprintf(stdout, "pcap.c : No File Limit returned\n");
#ifdef DEBUG
		fprintf(stderr, "pcap.c : No File Limit returned\n");
#endif
		perror("No File Limit returned");
                exit(EXIT_FAILURE);
	}


	/*
	* Become a session leader to lose controlling TTY.
	*/
	if ((pid = fork()) < 0)
	{
		fprintf(stdout, "Fork Failed\n");
#ifdef DEBUG
		fprintf(stderr, "Fork Failed\n");
#endif
		perror("Failed");
                exit(EXIT_FAILURE);
	}
	else if (pid != 0) /* parent */
		exit(EXIT_SUCCESS);

	setsid();

	/*
	* Ensure future opens won't allocate controlling TTYs.
	*/
	sa.sa_handler = SIG_IGN;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	if (sigaction(SIGHUP, &sa, NULL) < 0)
	{
#ifdef DEBUG1
		syslog(LOG_ERR, "pcap.c : can't ignore SIGHUP\n");
#endif
                exit(EXIT_FAILURE);
	}


	if ((pid = fork()) < 0)
	{
		fprintf(stdout, "Fork Failed\n");
#ifdef DEBUG
		fprintf(stderr, "Fork Failed\n");
#endif
		perror("Failed");
                exit(EXIT_FAILURE);
	}
	else if (pid != 0) /* parent */
		exit(EXIT_SUCCESS);

	/*
	* Change the current working directory to the root so
	* we won't prevent file systems from being unmounted.
	*/
	if (chdir("/") < 0)
	{
		perror("can't change directory to /");
                exit(EXIT_FAILURE);
	}

	/*
	* Close all open file descriptors.
	*/
	if (rl.rlim_max == RLIM_INFINITY)
		rl.rlim_max = 1024;
	for (i = 0; i < rl.rlim_max; i++)
	//for (i = 0; i < 3; i++)
		close(i);

	/*
	* Attach file descriptors 0, 1, and 2 to /dev/null.
	*/
	fd0 = open("/dev/null", O_RDWR);
	fd1 = dup(0);
	fd2 = dup(0);

	/*
	* Initialize the log file.
	*/
	openlog(cmd, LOG_CONS, LOG_DAEMON);
	if (fd0 != 0 || fd1 != 1 || fd2 != 2)
	{
#ifdef DEBUG1
		syslog(LOG_ERR, "unexpected file descriptors %d %d %d", fd0, fd1, fd2);
#endif
		exit(EXIT_FAILURE);
	}
	//syslog(LOG_INFO, "daemonize() ::rl.rlim_max = %d RLIM_INFINITY = %d\n", rl.rlim_max, RLIM_INFINITY );
}


int lockfile(int fd)
{
	struct flock fl;

	fl.l_type = F_WRLCK;
	fl.l_start = 0;
	fl.l_whence = SEEK_SET;
	fl.l_len = 0;

	return(fcntl(fd, F_SETLK, &fl));
}



int already_running(void)
{
	int     fd;
	char    buf[16];
	errno =  0;
#ifdef DEBUG1
	syslog(LOG_INFO, "before open %s: %s", LOCKFILE, strerror(errno));
#endif
	fd = open(LOCKFILE, O_RDWR|O_CREAT, LOCKMODE);
	//fd = open(LOCKFILE, O_RDWR|O_CREAT);
	if (fd < 0)
	{
#ifdef DEBUG1
		syslog(LOG_ERR, "already_running()::can't open %s: %s", LOCKFILE, strerror(errno));
#endif
		exit(EXIT_FAILURE);
	}
	//syslog(LOG_INFO, "already_running()::after open %s: %s", LOCKFILE, strerror(errno));

	if (lockfile(fd) < 0)
	{
        	if (errno == EACCES || errno == EAGAIN)
		{
			close(fd);
			return(1);
		}
#ifdef DEBUG1
		syslog(LOG_ERR, "already_running()::can't lock %s: %s", LOCKFILE);
#endif
		perror("can't lock");
		exit(EXIT_FAILURE);
    	}

#ifdef DEBUG1
	syslog(LOG_INFO, "already_running()::truncating %s: %d", LOCKFILE, fd);
#endif
	ftruncate(fd, 0);
	sprintf(buf, "%ld", (long)getpid());
	write(fd, buf, strlen(buf)+1);

	//close(fd);
	return(0);
}

#ifdef WRT54GL
int selectchannel(char *promdev)
{
	char command[400];
	char result[400];
	char *resultptr;
	struct stat wifistatbuf;
	char outputline[500];

	memset(command, 0, 400);
	memset(result, 0, 400);


	memset(command, 0, 400);
	sprintf(command, "wl scan");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);


	memset(command, 0, 400);
	sprintf(command, "sleep 5");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);


	memset(command, 0, 400);
	sprintf(command, "rm -rf /tmp/wifiscan");
	memset(command, 0, 400);
	sprintf(command, "wl scanresults  | grep 'No scan results' > /tmp/wifiscan", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	stat("/tmp/wifiscan", &wifistatbuf);

	if(wifistatbuf.st_size > 1)
	{
		fprintf(stderr, "No Wireless Networks Avaliable now\n");
		clearpromiscousmode(promdev);
		
		exit(EXIT_FAILURE);
	//	return 0;
	}

	memset(command, 0, 400);
	//sprintf(command, "iwlist %s scan | grep 'Address:|Channel:|Signal level=' | sed -e 's/Cell .*Address: (.*)/\1/g' -e 's/Channel:([0-9]*)/\1/g' -e 's/Quality=.*Signal level=([-0-9]*) dBm/\1/g' | awk  'ORS=NR%3?' ':' \n'' | awk '{print $3 ' ' $2 ' ' $1}' |  sort -n -r | head -n 1 > /tmp/resultstr", promdev);
	//sprintf(command, "iwlist %s scan | grep 'Address:\\|Channel:\\|Signal level=' | sed -e 's/Cell .*Address: \\(.*\\)/\\1/g' -e 's/Channel:\\([0-9]*\\)/\\1/g' -e 's/Quality=.*Signal level=\\([-0-9]*\\) dBm/\\1/g' | awk  'ORS=NR\%3?\" \":\" \\n\"' | awk '{print $3 \" \" $2 \" \" $1}' |  sort -n -r |head -n 1", promdev);

// wl scanresults | grep "^Mode\|^BSSID" | sed -e 's/Mode:.*RSSI:[ \t]*\([-0-9]*\) dBm.*Channel: \([0-9]*\)/\1 \2/g' -e 's/BSSID: \(.*\)[ \t]*Cap.*/\1/g' | awk 'ORS=NR%2?" ":"\n"' | sort -n -r > /tmp/wlanstats
//Latest command
// wl scanresults | grep "^Mode\|^BSSID\|SSID" | sed -e 's/Mode:.*RSSI:[ \t]*\([-0-9]*\) dBm.*Channel: \([0-9]*\)/\1 \2/g' -e 's/BSSID: \(.*\)[ \t]*Cap.*/\1/g' -e 's/SSID: "\(.*\)"/\1/g' | sed -e 's/://g' | awk 'ORS=NR%3?" ":"\n"' | awk '{print $2 " " $3 " " $1 " " $4}' | sort -n -r > /tmp/wlanstats

	sprintf(command, "wl scanresults | grep '^Mode\\|^BSSID\\|SSID' | sed -e 's/Mode:.*RSSI:[ \\t]*\\([-0-9]*\\) dBm.*Channel: \\([0-9]*\\)/\\1 \\2/g' -e 's/BSSID: \\(.*\\)[ \\t]*Cap.*/\\1/g' -e 's/SSID: \"\\(.*\\)\"/\\1/g' | sed -e 's/://g' | awk 'ORS=NR%%3\?\" \":\"\\n\"' | awk '{print $2 \" \" $3 \" \" $1 \" \" $4}' | sort -n -r > /tmp/resultstr");

	//sprintf(command, "iwlist %s scan | grep 'Address:\\|Channel:\\|Signal level=' | sed -e 's/Cell .*Address: \\(.*\\)/\\1/g' -e 's/Channel:\\([0-9]*\\)/\\1/g' -e 's/Quality=.*Signal level=\\([-0-9]*\\) dBm/\\1/g' | awk 'ORS=NR%%3\?\" \":\" \\n\"' | awk '{print $3 \" \" $2 \" \" $1}' |  sort -n -r | head -n 1 > /tmp/resultstr", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	FILE *fp, *resfp;
	int signal = 0, channel = 0;
	char *mac, *sptr = NULL, *startptr;
	char cellmacaddress[50];
	char essid[500];
	int iter = 0;

	fp = fopen("/tmp/resultstr", "r");

	if(fp)
	{
		while(sptr = fgets(result, 400, fp))
		{
			resultptr = result;
			resultptr[strlen(result) - 1] = '\0';
#ifdef DEBUG
			fprintf(stderr, "Result: %s \n", resultptr);
#endif

			signal = atoi(resultptr);
#ifdef DEBUG
			fprintf(stderr, "Signal = %d\n", signal);
			fflush(stderr);
#endif
			while(*resultptr != ' ')
				++resultptr;

			++resultptr;

			channel = atoi(resultptr);
#ifdef DEBUG
			fprintf(stderr, "Channel = %d\n", channel);
			fflush(stderr);
#endif

			if((signal == 0) || (signal == 0 && channel == 0))
			{
#ifdef DEBUG
				fprintf(stderr, "Ignoring WAP since signal and channel are 0\n");
#endif
				continue;
				//return 0;
			}

			while(*resultptr != ' ')
				++resultptr;

			++resultptr;

			startptr = resultptr;
			while(*resultptr != ' ')
				++resultptr;
			memset(essid, 0, 500);
			strncpy(essid, startptr, resultptr-startptr);
			essid[resultptr-startptr+1] = '\0';

			++resultptr;

			mac = resultptr;

			memset(cellmacaddress, 0, 50);
			strcpy(cellmacaddress, mac);
#ifdef DEBUG
			fprintf(stderr, "Signal = %d Channel = %d ESSID = %s MAC = %s \n", signal, channel, essid, cellmacaddress);
			fflush(stderr);
#endif

			if(PRINT_SCANNED_WAP)
			{
				memset(outputline, 0, 500);
				sprintf(outputline, "PCAPWIFISCAN;%ld;%d;%d;%s;%s\n", time(0), signal, channel, essid, cellmacaddress);
				if(resultsfilename)
				{
					resfp = fopen(resultsfilename, "a");
					if(resfp != NULL)
					{
						fwrite(outputline, 1, strlen(outputline), resfp);
						fclose(resfp);
					}
				}
				else
				{
					//fprintf(stdout, "UDPLATENCY;%d;OK;%s;%ld;%ld;%ld;%ld;%d;%d\n", time(NULL), url, (long)avgrtt, (long)minrtt, (long)maxrtt, (long)stddeviation, totaldatagramsreceived, numdatagrams - totaldatagramsreceived );
					fprintf(stdout, "%s", outputline);
					//fprintf(stdout, "PCAPWIFISCAN;%ld;%d;%d;%s;%s\n", time(0), signal, channel, essid, cellmacaddress);
					fflush(stdout);
				}
			}
			
			if(WAP_MAC)
			{
				//connect to desired WAP with MAC
				if(!strcmp(WAP_MAC, cellmacaddress))
				{
					memset(command, 0, 400);
					sprintf(command, "wl channel %d", channel);
#ifdef DEBUG
					fprintf(stderr, "Connecting to Desire WAP MAC: %s \n", cellmacaddress);
					fprintf(stderr, "Executing command: %s \n", command);
#endif
					system(command);
				}
			}
			else
			{
				//connect to WAP with strongest signal strength
				if(iter==0)
				{

					memset(command, 0, 400);
					sprintf(command, "wl channel %d", channel);
#ifdef DEBUG
					fprintf(stderr, "Connecting to strongest signal WAP MAC: %s \n", cellmacaddress);
					fprintf(stderr, "Executing command: %s \n", command);
#endif
					system(command);
				}
			}
			++iter;
			memset(result, 0, 400);
		}
		remove("/tmp/resultstr");
	}
	else
	{
		return 0;
	}
	return 1;



}

void setpromiscousmode(char *promdev)
{
	char command[30];
	memset(command, 0, 30);
	sprintf(command, "wl up");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl ap 0");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl disassoc");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl passive 1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl monitor 1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl promisc 1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);
}

void clearpromiscousmode(char *promdev)
{
	char command[30];
	memset(command, 0, 30);
	sprintf(command, "wl down");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl passive 0");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl monitor 0");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl promisc 0");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl restart");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl up");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);
}
#else
#ifdef ALIX
int selectchannel(char *promdev)
{
	char command[400];
	char result[400];
	char *resultptr;
	struct stat wifistatbuf;
	char outputline[500];

	memset(result, 0, 400);
	memset(command, 0, 400);
	sprintf(command, "wlanconfig ath0 destroy > /dev/null 2>&1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(result, 0, 400);
	memset(command, 0, 400);
	sprintf(command, "wlanconfig ath1 destroy > /dev/null 2>&1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);


	memset(result, 0, 400);
	memset(command, 0, 400);
	sprintf(command, "wlanconfig ath0 create wlandev %s wlanmode adhoc", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	executecommand(command, result);
	if(!strstr(result, "ath0"))
	{
#ifdef DEBUG
		fprintf(stderr, "Could not create ath0 device");
#endif
		return 0;
	}
	//system(command);

	memset(result, 0, 400);
	memset(command, 0, 400);
	sprintf(command, "ifconfig ath0 up");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(result, 0, 400);
	memset(command, 0, 400);
	sprintf(command, "wlanconfig ath0 list scan > /dev/null 2>&1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(result, 0, 400);
	memset(command, 0, 400);
	sprintf(command, "sleep 5");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 400);


	//sprintf(command, "iwlist %s scan | grep 'Address:\\|Channel:\\|Signal level=' | sed -e 's/Cell .*Address: \\(.*\\)/\\1/g' -e 's/Channel:\\([0-9]*\\)/\\1/g' -e 's/Quality=.*Signal level=\\([-0-9]*\\) dBm/\\1/g' | awk 'ORS=NR%%3\?\" \":\" \\n\"' | awk '{print $3 \" \" $2 \" \" $1}' |  sort -n -r | head -n 1 > /tmp/resultstr", promdev);

	//iwlist ath0 scan | grep 'Address:\|Channel\|Signal level=\|ESSID:' | sed -e 's/.*Address: \(.*\)/\1/g' -e 's/.*(Channel \([0-9]*\))/\1/g' -e 's/.*Signal level=\([-0-9]*\) dBm.*/\1/g' -e 's/.*ESSID:"\(.*\)"/\1/g' | sed -e 's/://g' | awk 'ORS=NR%4?" ":"\n"' |  awk '{print $4 " " $3 " " $2 " " $1}'
	//iwlist ath0 scan | grep 'Address:\\|Channel\\|Signal level=\\|ESSID:' | sed -e 's/.*Address: \\(.*\\)/\\1/g' -e 's/.*(Channel \\([0-9]*\\))/\\1/g' -e 's/.*Signal level=\\([-0-9]*\\) dBm.*/\\1/g' -e 's/.*ESSID:\"\\(.*\\)\"/\\1/g' | sed -e 's/://g' | awk 'ORS=NR%%4\?\" \":\"\\n\"' |  awk '{print $4 \" \" $3 \" \" $2 \" \" $1}' | sort -n -r > /tmp/resultstr

	sprintf(command, "iwlist ath0 scan | grep 'Address:\\|Channel\\|Signal level=\\|ESSID:' | sed -e 's/.*Address: \\(.*\\)/\\1/g' -e 's/.*(Channel \\([0-9]*\\))/\\1/g' -e 's/.*Signal level=\\([-0-9]*\\) dBm.*/\\1/g' -e 's/.*ESSID:\"\\(.*\\)\"/\\1/g' | sed -e 's/://g' | awk 'ORS=NR%%4\?\" \":\"\\n\"' |  awk '{print $4 \" \" $3 \" \" $2 \" \" $1}' | sort -n -r > /tmp/resultstr");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);


	memset(result, 0, 400);
	memset(command, 0, 400);
	sprintf(command, "ifconfig ath0 down");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(result, 0, 400);
	memset(command, 0, 400);
	sprintf(command, "wlanconfig ath0 destroy");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(result, 0, 400);
	memset(command, 0, 400);
	sprintf(command, "wlanconfig ath1 create wlandev wifi0 wlanmode monitor");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	executecommand(command, result);
	if(!strstr(result, "ath1"))
	{
#ifdef DEBUG
		fprintf(stderr, "Could not create ath1 device");
#endif
		return 0;
	}

	FILE *fp, *resfp;
	int signal = 0, channel = 0;
	char *mac, *sptr = NULL, *startptr;
	char cellmacaddress[50];
	char essid[500];
	int iter = 0;

	fp = fopen("/tmp/resultstr", "r");

	if(fp)
	{
		while(sptr = fgets(result, 400, fp))
		{
			resultptr = result;
			resultptr[strlen(result) - 1] = '\0';
#ifdef DEBUG
			fprintf(stderr, "Result: %s \n", resultptr);
#endif

			signal = atoi(resultptr);
#ifdef DEBUG
			fprintf(stderr, "Signal = %d\n", signal);
			fflush(stderr);
#endif
			while(*resultptr != ' ')
				++resultptr;

			++resultptr;

			channel = atoi(resultptr);
#ifdef DEBUG
			fprintf(stderr, "Channel = %d\n", channel);
			fflush(stderr);
#endif

			if((signal == 0) || (signal == 0 && channel == 0))
			{
#ifdef DEBUG
				fprintf(stderr, "Ignoring WAP since signal and channel are 0\n");
#endif
				continue;
				//return 0;
			}

			while(*resultptr != ' ')
				++resultptr;

			++resultptr;

			startptr = resultptr;
			while(*resultptr != ' ')
				++resultptr;
			memset(essid, 0, 500);
			strncpy(essid, startptr, resultptr-startptr);
			essid[resultptr-startptr+1] = '\0';

			++resultptr;

			mac = resultptr;

			memset(cellmacaddress, 0, 50);
			strcpy(cellmacaddress, mac);
#ifdef DEBUG
			fprintf(stderr, "Signal = %d Channel = %d ESSID = %s MAC = %s \n", signal, channel, essid, cellmacaddress);
			fflush(stderr);
#endif

			if(PRINT_SCANNED_WAP)
			{
				memset(outputline, 0, 500);
				sprintf(outputline, "PCAPWIFISCAN;%ld;%d;%d;%s;%s\n", time(0), signal, channel, essid, cellmacaddress);
				if(resultsfilename)
				{
					resfp = fopen(resultsfilename, "a");
					if(resfp != NULL)
					{
						fwrite(outputline, 1, strlen(outputline), resfp);
						fclose(resfp);
					}
				}
				else
				{
					//fprintf(stdout, "UDPLATENCY;%d;OK;%s;%ld;%ld;%ld;%ld;%d;%d\n", time(NULL), url, (long)avgrtt, (long)minrtt, (long)maxrtt, (long)stddeviation, totaldatagramsreceived, numdatagrams - totaldatagramsreceived );
					fprintf(stdout, "%s", outputline);
					//fprintf(stdout, "PCAPWIFISCAN;%ld;%d;%d;%s;%s\n", time(0), signal, channel, essid, cellmacaddress);
					fflush(stdout);
				}
			}
			
			if(WAP_MAC)
			{
				//connect to desired WAP with MAC
				if(!strcmp(WAP_MAC, cellmacaddress))
				{
					memset(command, 0, 400);
					sprintf(command, "iwconfig ath1 channel %d", channel);
#ifdef DEBUG
					fprintf(stderr, "Connecting to Desire WAP MAC: %s channel = %d\n", cellmacaddress, channel);
					fprintf(stderr, "Executing command: %s \n", command);
#endif
					system(command);

				
					memset(result, 0, 400);
					memset(command, 0, 400);
					sprintf(command, "ifconfig ath1 up");
#ifdef DEBUG
					fprintf(stderr, "Executing command: %s \n", command);
#endif
					system(command);

				}
			}
			else
			{
				//connect to WAP with strongest signal strength
				if(iter==0)
				{
					memset(command, 0, 400);
					sprintf(command, "iwconfig ath1 channel %d", channel);
#ifdef DEBUG
					fprintf(stderr, "Connecting to strongest signal WAP MAC: %s channel = %d \n", cellmacaddress, channel);
					fprintf(stderr, "Executing command: %s \n", command);
#endif
					system(command);


					memset(result, 0, 400);
					memset(command, 0, 400);
					sprintf(command, "ifconfig ath1 up");
#ifdef DEBUG
					fprintf(stderr, "Executing command: %s \n", command);
#endif
					system(command);

				}
			}
			++iter;
			memset(result, 0, 400);
		}
		remove("/tmp/resultstr");
	}
	else
	{
		return 0;
	}
	return 1;
}

void setpromiscousmode(char *promdev)
{
/*
	char command[30];
	memset(command, 0, 30);
	sprintf(command, "wl up");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl ap 0");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl disassoc");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl passive 1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl monitor 1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl promisc 1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);
*/
}

void clearpromiscousmode(char *promdev)
{
	char command[30];
	memset(command, 0, 30);
	sprintf(command, "ifconfig ath1 down > /dev/null 2>&1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wlanconfig ath1 destroy > /dev/null 2>&1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

}

#else
#ifdef DDWRT_WNR3500L
int selectchannel(char *promdev)
{
	char *str1, *token, *sptr, *mac_ptr;
	char *saveptr1, *saveptr2;
	int j;
	FILE *fp, *resfp;
	char result[2048];
	char command[400];
	char outputline[500];
	char mac[100], max_mac[100];
	char ssid[100], max_ssid[100];
	int channel, max_channel;
	int signal, max_signal;
	int noise, max_noise;
	int sigstrength, max_sigstrength = -99999;

	memset(command, 0, 400);
	memset(result, 0, 2048);


	memset(command, 0, 400);
	sprintf(command, "rm -rf /tmp/resultstr");
	memset(command, 0, 400);
//Latest command
	sprintf(command, "site_survey 2>&1 | grep 'BSSID' | sed -e 's/\\[/;/g' -e 's/\\]/;/g' -e 's/ //g' -e 's/://g' > /tmp/resultstr");

#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	fp = fopen("/tmp/resultstr", "r");

	if(fp)
	{
		memset(result, 0, 2048);
		memset(ssid, 0, 100);
		memset(mac, 0, 100);
		while(sptr = fgets(result, 2048, fp))
		{
           		for (j = 1, str1 = result; ; j++, str1 = NULL)
			{
               			token = strtok_r(str1, ";" , &saveptr1);
				if (token == NULL)
				{
					if((signal == 0) || (signal == 0 && channel == 0))
					{
#ifdef DEBUG
						fprintf(stderr, "Ignoring WAP since signal and channel are 0\n");
#endif
						break;
						//return 0;
					}
					sigstrength = ((signal - noise)*1.5) + ((signal +90)*1.5);
					if(sigstrength > max_sigstrength)
					{
						memset(max_ssid, 0, 100);
						memset(max_mac, 0, 100);
						max_signal = signal;
						max_noise = noise;
						max_sigstrength = sigstrength;
						max_channel = channel;
						strcpy(max_ssid, ssid);
						strcpy(max_mac, mac);
					}
#ifdef DEBUG1
					fprintf(stderr, "signal = %d channel = %d ssid = %s mac = %s noise = %d sigstrength = %d\n", signal, channel, ssid, mac, noise, sigstrength);
#endif
					if(PRINT_SCANNED_WAP)
					{
						memset(outputline, 0, 500);
						sprintf(outputline, "PCAPWIFISCAN;%ld;%d;%d;%s;%s\n", time(0), signal, channel, ssid, mac);
						if(resultsfilename)
						{
							resfp = fopen(resultsfilename, "a");
							if(resfp != NULL)
							{
								fwrite(outputline, 1, strlen(outputline), resfp);
								fclose(resfp);
							}
						}
						else
						{
							fprintf(stdout, "%s", outputline);
							fflush(stdout);
						}
					}

					if(WAP_MAC)
					{
						//connect to desired WAP with MAC
						if(!strcmp(WAP_MAC, mac))
						{
							memset(mac_part1, 0, 20);
							memset(mac_part2, 0, 20);
							mac_ptr = mac;
							strncpy(mac_part1, mac_ptr, 8 );
							mac_part1[8] = '\0';
							mac_ptr += 8;
							strncpy(mac_part2, mac_ptr, 2 );
							mac_part2[2] = '\0';
							memset(command, 0, 400);
							sprintf(command, "wl -i eth1 channel %d", channel);
#ifdef DEBUG
							fprintf(stderr, "Connecting to Desire WAP MAC: %s mac_part1 = %s mac_part2 = %s\n", mac, mac_part1, mac_part2);
							fprintf(stderr, "Executing command: %s \n", command);
#endif
							system(command);
							return 1;
						}
					}
                   			break;
				}

				if(j == 3)
					strcpy(ssid, token);
				if(j == 5)
					strcpy(mac, token);
				if(j == 7)
					channel = atoi(token);
				if(j == 9)
				{
					signal = atoi(token);
				}
				if(j == 11)
					noise = atoi(token);

           		}
		}

		if(max_sigstrength != -99999)
		{

			memset(mac_part1, 0, 20);
			memset(mac_part2, 0, 20);
			mac_ptr = max_mac;
			strncpy(mac_part1, mac_ptr, 8 );
			mac_part1[8] = '\0';
			mac_ptr += 8;
			strncpy(mac_part2, mac_ptr, 2 );
			mac_part2[2] = '\0';
			memset(command, 0, 400);
			sprintf(command, "wl -i eth1 channel %d", max_channel);
#ifdef DEBUG
			fprintf(stderr, "MAX Record: signal = %d noise = %d signalstrength = %d channel = %d ssid = %s mac = %s\n", max_signal, max_noise, max_sigstrength, max_channel, max_ssid, max_mac);
			fprintf(stderr, "Connecting to strongest signal WAP MAC: %s mac_part1 = %s mac_part2 = %s\n", max_mac, mac_part1, mac_part2);
			fprintf(stderr, "Executing command: %s \n", command);
#endif
			system(command);
			return 1;
		}
		else
			return 0;
	}
	else
		return 0;

}

void setpromiscousmode(char *promdev)
{
	char command[30];
	memset(command, 0, 30);
	sprintf(command, "wl -i eth1 up");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl -i eth1 ap 0");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl -i eth1 disassoc");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	/*memset(command, 0, 30);
	sprintf(command, "wl passive 1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);*/

	memset(command, 0, 30);
	sprintf(command, "wl -i eth1 monitor 1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

/*	memset(command, 0, 30);
	sprintf(command, "wl -i eth1 promisc 1");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);*/
}

void clearpromiscousmode(char *promdev)
{
	char command[30];
	memset(command, 0, 30);
	sprintf(command, "wl -i eth1 down");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

/*	memset(command, 0, 30);
	sprintf(command, "wl passive 0");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);*/

	memset(command, 0, 30);
	sprintf(command, "wl -i eth1 monitor 0");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

/*	memset(command, 0, 30);
	sprintf(command, "wl -i eth1 promisc 0");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);*/

	memset(command, 0, 30);
	sprintf(command, "wl -i eth1 restart");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "wl -i eth1 up");
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);
}
#else

// for Linksys WRT160NL
int selectchannel(char *promdev)
{
	char command[400];
	char result[400];
	char *resultptr, *mac_ptr;
	struct stat wifistatbuf;
	int iter = 0;

	memset(command, 0, 400);
	memset(result, 0, 400);


	memset(command, 0, 400);
	sprintf(command, "ifconfig %s down", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);


	memset(command, 0, 400);
	sprintf(command, "iwconfig %s mode managed", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 400);
	sprintf(command, "ifconfig %s up", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 400);
	sprintf(command, "rm -rf /tmp/wifiscan");
	memset(command, 0, 400);
	sprintf(command, "iwlist %s scan | grep 'No scan results' > /tmp/wifiscan", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	stat("/tmp/wifiscan", &wifistatbuf);

	if(wifistatbuf.st_size > 0)
	{
#ifdef DEBUG
		fprintf(stderr, "No Wireless Networks Avaliable\n");
#endif
		remove("/tmp/wifiscan");
		return 0;
	}
	remove("/tmp/wifiscan");

	memset(command, 0, 400);
	//sprintf(command, "iwlist %s scan | grep 'Address:|Channel:|Signal level=' | sed -e 's/Cell .*Address: (.*)/\1/g' -e 's/Channel:([0-9]*)/\1/g' -e 's/Quality=.*Signal level=([-0-9]*) dBm/\1/g' | awk  'ORS=NR%3?' ':' \n'' | awk '{print $3 ' ' $2 ' ' $1}' |  sort -n -r | head -n 1 > /tmp/resultstr", promdev);
	//sprintf(command, "iwlist %s scan | grep 'Address:\\|Channel:\\|Signal level=' | sed -e 's/Cell .*Address: \\(.*\\)/\\1/g' -e 's/Channel:\\([0-9]*\\)/\\1/g' -e 's/Quality=.*Signal level=\\([-0-9]*\\) dBm/\\1/g' | awk  'ORS=NR\%3?\" \":\" \\n\"' | awk '{print $3 \" \" $2 \" \" $1}' |  sort -n -r |head -n 1", promdev);
	//sprintf(command, "iwlist %s scan | grep 'Address:\\|Channel:\\|Signal level=' | sed -e 's/Cell .*Address: \\(.*\\)/\\1/g' -e 's/Channel:\\([0-9]*\\)/\\1/g' -e 's/Quality=.*Signal level=\\([-0-9]*\\) dBm/\\1/g' | awk 'ORS=NR%%3\?\" \":\" \\n\"' | awk '{print $3 \" \" $2 \" \" $1}' |  sort -n -r | head -n 1 > /tmp/resultstr", promdev);
	// Latest command
	// iwlist wlan0 scan | grep 'Address:\|Channel:\|Signal level=\|ESSID:'| sed -e 's/Cell .*Address: \(.*\)/\1/g' -e 's/Channel:\([0-9]*\)/\1/g' -e 's/Quality=.*Signal level=\([-0-9]*\) dBm/\1/g' -e 's/ESSID:\"\(.*\)\"/\1/g'| sed -e 's/://g'| awk  'ORS=NR%4?" ":" \n"'| awk '{print $3 " " $2 " " $1 " " $4}' | sort -n -r

	sprintf(command, "iwlist %s scan | grep 'Address:\\|Channel:\\|Signal level=\\|ESSID:' | sed -e 's/Cell .*Address: \\(.*\\)/\\1/g' -e 's/Channel:\\([0-9]*\\)/\\1/g' -e 's/Quality=.*Signal level=\\([-0-9]*\\) dBm/\\1/g' -e 's/ESSID:\"\\(.*\\)\"/\\1/g' | sed -e 's/://g'  | awk 'ORS=NR%%4\?\" \":\" \\n\"' | awk '{print $3 \" \" $2 \" \" $4 \" \" $1}' |  sort -n -r > /tmp/resultstr", promdev);
	//sprintf(command, "iwlist %s scan | grep 'Address:\\|Channel:\\|Signal level=\\|ESSID:' | sed -e 's/Cell .*Address: \\(.*\\)/\\1/g' -e 's/Channel:\\([0-9]*\\)/\\1/g' -e 's/Quality=.*Signal level=\\([-0-9]*\\) dBm/\\1/g -e 's/\".*\"/\\1/g' | awk 'ORS=NR%%3\?\" \":\" \\n\"' | awk '{print $3 \" \" $2 \" \" $1}' |  sort -n -r > /tmp/resultstr", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	FILE *fp, *resfp;
	int signal = 0, channel = 0;
	char *mac, *startptr;
	char cellmacaddress[50];
	char essid[500];
	char outputline[500];
	char *sptr = NULL;

	fp = fopen("/tmp/resultstr", "r");

	if(fp)
	{

		while(sptr = fgets(result, 400, fp))
		{
			resultptr = result;
			resultptr[strlen(result) - 1] = '\0';
#ifdef DEBUG
			fprintf(stderr, "Result: %s \n", resultptr);
#endif

			signal = atoi(resultptr);
#ifdef DEBUG
			fprintf(stderr, "Signal = %d\n", signal);
			fflush(stderr);
#endif
			while(*resultptr != ' ')
				++resultptr;

			++resultptr;

			channel = atoi(resultptr);
#ifdef DEBUG
			fprintf(stderr, "Channel = %d\n", channel);
			fflush(stderr);
#endif

			if((signal == 0) || (signal == 0 && channel == 0))
			{
#ifdef DEBUG
				fprintf(stderr, "Ignoring WAP since signal and channel are 0\n");
#endif
				continue;
				//return 0;
			}

			while(*resultptr != ' ')
				++resultptr;

			++resultptr;

			startptr = resultptr;
			while(*resultptr != ' ')
				++resultptr;
			memset(essid, 0, 500);
			strncpy(essid, startptr, resultptr-startptr);
			essid[resultptr-startptr+1] = '\0';

			++resultptr;

			mac = resultptr;

			memset(cellmacaddress, 0, 50);
			strcpy(cellmacaddress, mac);
#ifdef DEBUG
			fprintf(stderr, "Signal = %d Channel = %d ESSID = %s MAC = %s \n", signal, channel, essid, cellmacaddress);
			fflush(stderr);
#endif
			if(PRINT_SCANNED_WAP)
			{
				memset(outputline, 0, 500);
				sprintf(outputline, "PCAPWIFISCAN;%ld;%d;%d;%s;%s\n", time(0), signal, channel, essid, cellmacaddress);
				if(resultsfilename)
				{
					resfp = fopen(resultsfilename, "a");
					if(resfp != NULL)
					{
						fwrite(outputline, 1, strlen(outputline), resfp);
						fclose(resfp);
					}
				}
				else
				{
					//fprintf(stdout, "UDPLATENCY;%d;OK;%s;%ld;%ld;%ld;%ld;%d;%d\n", time(NULL), url, (long)avgrtt, (long)minrtt, (long)maxrtt, (long)stddeviation, totaldatagramsreceived, numdatagrams - totaldatagramsreceived );
					fprintf(stdout, "%s", outputline);
					//fprintf(stdout, "PCAPWIFISCAN;%ld;%d;%d;%s;%s\n", time(0), signal, channel, essid, cellmacaddress);
					fflush(stdout);
				}
			}

			if(WAP_MAC)
			{
				//connect to desired WAP with MAC
				if(!strcmp(WAP_MAC, cellmacaddress))
				{
					memset(mac_part1, 0, 20);
					memset(mac_part2, 0, 20);
					mac_ptr = cellmacaddress;
					strncpy(mac_part1, mac_ptr, 8 );
					mac_part1[8] = '\0';
					mac_ptr += 8;
					strncpy(mac_part2, mac_ptr, 2 );
					mac_part2[2] = '\0';
					memset(command, 0, 400);
					sprintf(command, "iwconfig %s channel %d", promdev, channel);
#ifdef DEBUG
					fprintf(stderr, "Connecting to Desire WAP MAC: %s mac_part1 = %s mac_part2 = %s\n", cellmacaddress, mac_part1, mac_part2);
					fprintf(stderr, "Executing command: %s \n", command);
#endif
					system(command);
				}
			}
			else
			{
				//connect to WAP with strongest signal strength
				if(iter==0)
				{
					memset(mac_part1, 0, 20);
					memset(mac_part2, 0, 20);
					mac_ptr = cellmacaddress;
					strncpy(mac_part1, mac_ptr, 8 );
					mac_part1[8] = '\0';
					mac_ptr += 8;
					strncpy(mac_part2, mac_ptr, 2 );
					mac_part2[2] = '\0';
					memset(command, 0, 400);
					sprintf(command, "iwconfig %s channel %d", promdev, channel);
#ifdef DEBUG
					fprintf(stderr, "Connecting to strongest signal WAP MAC: %s mac_part1 = %s mac_part2 = %s \n", cellmacaddress, mac_part1, mac_part2);
					fprintf(stderr, "Executing command: %s \n", command);
#endif
					system(command);
				}
			}
			++iter;
			memset(result, 0, 400);
		}
		remove("/tmp/resultstr");
	}
	else
	{
		return 0;
	}
	return 1;

	/*resultptr = result;
	resultptr[strlen(result) - 1] = '\0';
#ifdef DEBUG
	fprintf(stderr, "Result: %s \n", resultptr);
#endif

	signal = atoi(resultptr);
#ifdef DEBUG
	fprintf(stderr, "Signal = %d\n", signal);
	fflush(stderr);
#endif
	while(*resultptr != ' ')
		++resultptr;

	++resultptr;

	channel = atoi(resultptr);
#ifdef DEBUG
	fprintf(stderr, "Channel = %d\n", channel);
	fflush(stderr);
#endif

	if(signal == 0 && channel == 0)
	{
#ifdef DEBUG
		fprintf(stderr, "No Wireless Networks Avaliable\n");
#endif
		return 0;
	}

	while(*resultptr != ' ')
		++resultptr;

	++resultptr;

	mac = resultptr;

	memset(cellmacaddress, 0, 50);
	strcpy(cellmacaddress, mac);
#ifdef DEBUG
	fprintf(stderr, "Signal = %d Channel = %d MAC = %s \n", signal, channel, cellmacaddress);
	fflush(stderr);
#endif

	memset(command, 0, 400);
	sprintf(command, "iwconfig %s channel %d", promdev, channel);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);*/

}

void setpromiscousmode(char *promdev)
{
	char command[30];
	memset(command, 0, 30);
	sprintf(command, "ifconfig %s down", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "iwconfig %s mode monitor", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "ifconfig %s up", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);
}

void clearpromiscousmode(char *promdev)
{
	char command[30];
	memset(command, 0, 30);
	sprintf(command, "ifconfig %s down", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "iwconfig %s mode managed", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);

	memset(command, 0, 30);
	sprintf(command, "ifconfig %s up", promdev);
#ifdef DEBUG
	fprintf(stderr, "Executing command: %s \n", command);
#endif
	system(command);
}

#endif
#endif
#endif

static void mytermhandler(int signo)
{
#ifdef DEBUG1
	fprintf(stderr, "inside my term handler\n");
#endif
	if(wififlag)
		clearpromiscousmode(promdev);

#ifdef DEBUG1
	fprintf(stderr, "inside my term handler exiting\n");
#endif
	exit(EXIT_SUCCESS);
}

/*int pattern_match (const char *pattern, const char *string)
{
   const char *p = pattern, *n = string;
   char c;
   for (; (c = tolower (*p++)) != '\0'; n++)
     if (c == '*')
      {
      for (c = tolower (*p); c == '*'; c = tolower (*++p))
         ;
      for (; *n != '\0'; n++)
         if (tolower (*n) == c && pattern_match (p, n))
            return 1;
         else if (*n == '.')
            return 0;
         return c == '\0';
      }
      else
      {
        if (c != tolower (*n))
          return 0;
       }
   return *n == '\0';
}*/


int pattern_match (const char *pattern, const char *string)
{

	int i=0,j=0,k=0,count=0,l=0,k1=0;
 
	l=strlen(pattern);
 
	while (string[i]!='\0')
  	{
		if (string[i]==pattern[j])
		{
			i++;
			j++;
			k1=1;
        
			if (j==l)
			{
				j=0;
				k=1;
				count=count+1;
			}
		}
    		else
		{
			if (k1==1)
			{
				j=0;
				k1=0;
			}
			else
			i++;
		}
	}


	if (k==1)
	{
#ifdef DEBUG1
		fprintf(stderr, "The given sub-string is present in the main string\n");
#endif
		return 1;
	}
	else
	{
#ifdef DEBUG1
		if (k==0)
			printf("\n\nThe given sub-string is not present in the main string.\n");
#endif
		return 0;
	}
 
}

#ifdef WR1043ND

void execswconfig(double *tx, double *rx)
{
	FILE *fd;
	char result[400];
	char *resultptr, *sptr;
	fd = popen("swconfig dev rtl8366rb port 0 show", "r");
	if(fd)
	{
		//fgets(str, 100, fd);
		memset(result , 0, 400);
		while(sptr = fgets(result, 400, fd))
		{
			resultptr = result;
			resultptr[strlen(result) - 1] = '\0';
#ifdef DEBUG1
			fprintf(stderr, "Result: %s \n", resultptr);
#endif
			if(pattern_match("IfInOctets", result))
			{
#ifdef DEBUG1
				fprintf(stderr, "Matched Str: %s \n", resultptr);
#endif
				while(*resultptr && *resultptr != ':')
					++resultptr;

				resultptr += 2;
				*rx = atof(resultptr);

			}
			else if(pattern_match("IfOutOctets", result))
			{
#ifdef DEBUG1
				fprintf(stderr, "Matched Str: %s \n", resultptr);
#endif
				while(*resultptr && *resultptr != ':')
					++resultptr;

				resultptr += 2;
				*tx = atof(resultptr);
			}
			memset(result , 0, 400);
		}

		pclose(fd);
	}

	
}


void getwanstats()
{

	double rxstats = 0, currxstats = 0, prevrxstats = 0;
	double txstats = 0, curtxstats = 0, prevtxstats = 0;
	FILE *fp;

	char txoutfile[100], rxoutfile[100];

	if(outfile)
	{
		memset(txoutfile, 0, 100);
		memset(rxoutfile, 0, 100);

		sprintf(txoutfile, "%s_tx", outfile);
		sprintf(rxoutfile, "%s_rx", outfile);
	}

	execswconfig(&prevtxstats, &prevrxstats);
	while(1)
	{
		sleep(SAMPLERATE);
		execswconfig(&curtxstats, &currxstats);
		txstats = (curtxstats - prevtxstats) / SAMPLERATE;
		rxstats = (currxstats - prevrxstats) / SAMPLERATE;
		if (NULL == outfile)
		{
			fprintf(stderr,"txstats_sec = %ld curtxstats = %lf prevtxstats = %lf\n", (long)txstats, curtxstats, prevtxstats);
			fprintf(stderr,"rxstats_sec = %ld currxstats = %lf prevrxstats = %lf\n", (long)rxstats, currxstats, prevrxstats);
		}
		else
		{
			fp = fopen(txoutfile, "w");
			if(fp)
			{
          			fprintf(fp,"%ld", (long)txstats);
          			fclose(fp);
			}
			fp = fopen(rxoutfile, "w");
			if(fp)
			{
          			fprintf(fp,"%ld", (long)rxstats);
          			fclose(fp);
			}
		}

		prevtxstats = curtxstats;
		prevrxstats = currxstats;
		curtxstats = currxstats = 0;
	}

}
#else
#ifdef WR741ND

void execprocdev(double *tx, double *rx)
{
	FILE *fd;
	char result[1024]; 
	char command[400];
	char *resultptr, *sptr;
	double temp;
	memset(command, 0, 400);
	sprintf(command, "cat /proc/net/dev | grep \'%s:\' | awk \'{$1=$1;print}\' | sed \'s/%s:[ ]*//\' | sed \'s/%s: //\'", wandev, wandev, wandev);

#ifdef DEBUG1
	fprintf(stderr, "command: %s \n", command);
#endif
	fd = popen(command, "r");
	if(fd)
	{
		//fgets(str, 100, fd);
		memset(result , 0, 1024);
		while(sptr = fgets(result, 1024, fd))
		{
			resultptr = result;
			resultptr[strlen(result) - 1] = '\0';
#ifdef DEBUG1
			fprintf(stderr, "Result: %s \n", resultptr);
#endif
			sscanf(result, "%lf %lf %lf %lf %lf %lf %lf %lf %lf %lf", rx, &temp, &temp, &temp, &temp, &temp, &temp, &temp, tx, &temp);
			//memset(result , 0, 400);
		}

#ifdef DEBUG1
		fprintf(stderr, "execprocdev():: tx = %lf rx = %lf \n", *tx, *rx);
#endif
		pclose(fd);
	}

	
}


void getwanstats()
{

	double rxstats = 0, currxstats = 0, prevrxstats = 0;
	double txstats = 0, curtxstats = 0, prevtxstats = 0;
	FILE *fp;

	char txoutfile[100], rxoutfile[100];

	if(outfile)
	{
		memset(txoutfile, 0, 100);
		memset(rxoutfile, 0, 100);

		sprintf(txoutfile, "%s_tx", outfile);
		sprintf(rxoutfile, "%s_rx", outfile);
	}

	execprocdev(&prevtxstats, &prevrxstats);
	while(1)
	{
		sleep(SAMPLERATE);
		execprocdev(&curtxstats, &currxstats);
		txstats = (curtxstats - prevtxstats) / SAMPLERATE;
		rxstats = (currxstats - prevrxstats) / SAMPLERATE;
		if (NULL == outfile)
		{
			fprintf(stderr,"txstats_sec = %ld curtxstats = %lf prevtxstats = %lf\n", (long)txstats, curtxstats, prevtxstats);
			fprintf(stderr,"rxstats_sec = %ld currxstats = %lf prevrxstats = %lf\n", (long)rxstats, currxstats, prevrxstats);
		}
		else
		{
			fp = fopen(txoutfile, "w");
			if(fp)
			{
          			fprintf(fp,"%ld", (long)txstats);
          			fclose(fp);
			}
			fp = fopen(rxoutfile, "w");
			if(fp)
			{
          			fprintf(fp,"%ld", (long)rxstats);
          			fclose(fp);
			}
		}

		prevtxstats = curtxstats;
		prevrxstats = currxstats;
		curtxstats = currxstats = 0;
	}

}
#endif
#endif

void my_callback_wifi(u_char *useless, const struct pcap_pkthdr* pkthdr,const u_char* packet)
{
    static int count = 1;
    static int bytes = 0;
    static int last = 0;

    if (last == 0) last = pkthdr->ts.tv_sec;

#ifdef DEBUG1
    fprintf(stderr, "my_callback_wifi():: last = %ld pkthdr->ts.tv_sec = %ld SAMPLERATE = %d \n", last, pkthdr->ts.tv_sec, SAMPLERATE);
#endif

    if (pkthdr->ts.tv_sec - SAMPLERATE + 1 > last) {
       int duration = pkthdr->ts.tv_sec - last;
       int bytes_per_sec = bytes / duration;
       int packets_per_sec = count / duration;
       if (NULL == outfile) {
          fprintf(stderr,"packets=%d bytes=%d bytes_sec=%d packets_per_sec=%d duration=%d\n",count,bytes,bytes_per_sec, packets_per_sec, duration);
          fflush(stderr);
       } else {
          FILE *fp = fopen(outfile, "w");
          //fprintf(fp,"%d",bytes_per_sec);
          fprintf(fp,"%d", packets_per_sec);
          fclose(fp);
       }
       count = 0;
       bytes = 0;
       last = pkthdr->ts.tv_sec;
    }
    count++;
    bytes += pkthdr->len;
}



void my_callback(u_char *useless, const struct pcap_pkthdr* pkthdr,const u_char* packet)
{
    static int count = 1;
    static int bytes = 0;
    static int last = 0;

    if (last == 0) last = pkthdr->ts.tv_sec;

    if (pkthdr->ts.tv_sec - SAMPLERATE + 1 > last) {
       int duration = pkthdr->ts.tv_sec - last;
       int bytes_per_sec = bytes / duration;
       if (NULL == outfile) {
          fprintf(stderr,"packets=%d bytes=%d bytes_sec=%d duration=%d\n",count,bytes,bytes_per_sec,duration);
          fflush(stderr);
       } else {
          FILE *fp = fopen(outfile, "w");
          fprintf(fp,"%d",bytes_per_sec);
          fclose(fp);
       }
       count = 0;
       bytes = 0;
       last = pkthdr->ts.tv_sec;
    }
    count++;
    bytes += pkthdr->len;
}

int main(int argc,char **argv)
{
    char *dev;
    char *filter = NULL;
    char errbuf[PCAP_ERRBUF_SIZE];
    pcap_t* descr;
    const u_char *packet;
    struct pcap_pkthdr hdr;
    struct bpf_program fp;
    bpf_u_int32 net;
    bpf_u_int32 mask;
    char *pgmname;
    char command[1000];
    char wififilter[1024];
    struct stat wifistatbuf;

    if (argc < 3){
       fprintf(stdout,"pcap.c Version 1.10 Usage: %s dev outfile filter\n",argv[0]);
       return 0;
    } else {
       dev = argv[1];
       outfile = strcmp("stderr",argv[2]) == 0 ? NULL : argv[2];
       if (argc >= 4) filter = argv[3];
    }

    
    char *val;
    val = getenv("WAP_MAC");
    if(val)
    {
        WAP_MAC = val;
#ifdef DEBUG
        fprintf(stderr, "WAP_MAC = %s \n", WAP_MAC);
#endif
    }

    val = getenv("PRINT_SCANNED_WAP");
    if(val)
    {
        PRINT_SCANNED_WAP = atoi(val);
#ifdef DEBUG
        fprintf(stderr, "PRINT_SCANNED_WAP = %d \n", PRINT_SCANNED_WAP);
#endif
    }

    val = getenv("RESULTS_FILE");
    if(val)
    {
	resultsfilename = malloc(200);
	memset(resultsfilename, 0, 200);
	strncpy( resultsfilename, val, 199);
	resultsfilename[199] = '\0';
#ifdef DEBUG
	fprintf(stderr, "resultsfilename = %s \n", resultsfilename);
#endif
	remove(resultsfilename);

    }

    if(outfile)
    {
       memset(LOCKFILE, 0, 500);
       sprintf(LOCKFILE, "%s.pid", outfile);

       if ((pgmname = strrchr(argv[0], '/')) == NULL)
           pgmname = argv[0];
       else
           pgmname++;
       daemonize(pgmname);
       if (already_running()) 
       {
#ifdef DEBUG
          syslog(LOG_ERR, "pcap.c : daemon already running\n");
#endif
          exit(EXIT_FAILURE);
       }
    }

#if (defined WR1043ND || defined WR741ND) 
    if((strstr(dev, "eth0") != NULL) || (strstr(dev, "br-lan") != NULL) || (strstr(dev, "eth1") != NULL))
    {
         strcpy(wandev, dev);
         getwanstats();
         exit(EXIT_FAILURE);
    }

#endif

    if((strstr(dev, "wlan") != NULL) || (strstr(dev, "wifi") != NULL) || (strstr(dev, "ath") != NULL) || (strstr(dev, "prism") != NULL) || (strstr(dev, "eth1") != NULL))
    {
#ifdef DDWRT_WNR3500L
         wififlag = 1;
#else

         memset(command, 0, 1000);
         sprintf(command, "ifconfig -a | grep %s > /tmp/wifiname", dev);
#ifdef DEBUG
         fprintf(stderr, "Executing command: %s \n", command);
#endif
         system(command);

         stat("/tmp/wifiname", &wifistatbuf);

         if(wifistatbuf.st_size > 0)
         {
              wififlag = 1;
#ifdef DEBUG
              fprintf(stderr, "Wireless Interface %s Avaliable\n", dev);
#endif
         }
         else
         {
              wififlag = 0;
#ifdef DEBUG
              fprintf(stderr, "Wireless Interface %s NOT Avaliable\n", dev);
#endif
              remove("/tmp/wifiname");
              exit(EXIT_FAILURE);
         }
         remove("/tmp/wifiname");

#endif
         memset(promdev, 0, 10);
         strncpy(promdev, dev, 10);

         /*signal(SIGTERM, mytermhandler);*/

         if(wififlag)
         {
              wififlag = selectchannel(dev);
         }

         if(wififlag)
         {
              setpromiscousmode(dev);
#ifdef ALIX
              dev = "ath1";
#ifdef DEBUG
              fprintf(stderr, "ALIX device to sniff on %s interface\n", dev);
#endif
#endif
         }
#ifdef ALIX
         else
         {
#ifdef DEBUG
              fprintf(stderr, "Error while selecting channel for interface %s\n", dev);
#endif
              exit(EXIT_FAILURE);
         }
#endif
    }

    if (filter != NULL) {
       if (pcap_lookupnet(dev, &net, &mask, errbuf) == -1) {
           fprintf(stderr, "Can't get netmask for device %s\n", dev);
           if(pcap_lookupnet("eth0", &net, &mask, errbuf) == -1) {
               fprintf(stderr, "Can't get netmask for device eth0\n");
               net = 0;
               mask = 0;
           }
       }
    }

    descr = pcap_open_live(dev, SNAPLEN, 1, 1000, errbuf);
    if (descr == NULL) {
       printf("pcap_open_live(): %s\n",errbuf);
       exit(1);
    }

    if (filter != NULL) {
       if (pcap_compile(descr, &fp, filter, 0, net) == -1) {
          fprintf(stderr, "Couldn't parse filter %s: %s\n", filter, pcap_geterr(descr));
          return(2);
       }
       if (pcap_setfilter(descr, &fp) == -1) {
          fprintf(stderr, "Couldn't install filter %s: %s\n", filter, pcap_geterr(descr));
          return(2);
       }
    }
#if (defined DDWRT_WNR3500L || defined WR1043ND || defined WR741ND || defined WRT160NL)
    else
    {
       if(wififlag)
       {
          memset(wififilter, 0, 1024);
          sprintf(wififilter, "wlan[16:4] = 0x%s and wlan[20] = 0x%s and not ether broadcast", mac_part1, mac_part2);
#ifdef DEBUG
          fprintf(stderr, "Applying wififilter %s \n", wififilter);
#endif
          if (pcap_compile(descr, &fp, wififilter, 0, net) == -1) {
            fprintf(stderr, "Couldn't parse filter %s: %s\n", filter, pcap_geterr(descr));
            return(2);
          }
          if (pcap_setfilter(descr, &fp) == -1) {
            fprintf(stderr, "Couldn't install filter %s: %s\n", filter, pcap_geterr(descr));
            return(2);
          }
       }
    }
#endif

    // loop
    if(!wififlag)
    {
          pcap_loop(descr,-1,my_callback,NULL);
    }
    else
    {
          pcap_loop(descr,-1, my_callback_wifi ,NULL);
          clearpromiscousmode(dev);
    }
#ifdef DEBUG
    fprintf(stderr,"\nDone processing packets... wheew!\n");
#endif
    return 0;
}
