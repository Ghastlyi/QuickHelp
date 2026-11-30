#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/dispatch.h>
#include "common.h"

int main(void){
   int coid = name_open(ATTACH_POINT, 0);
   if (coid == -1){
      perror("worker: name_open failed");
      return EXIT_FAILURE;
   }
   heartbeat_msg_t msg;
   msg.type = MSG_HEARTBEAT;
   msg.subtype = 0;
   msg.worker_pid = getpid();
   msg.seq = 0;
   while (1){
      msg.seq++;
      msg.temp_c = 42.0f + (float)(msg.seq % 5) * 0.3f;
      msg.voltage_v = 12.1f;
      if (MsgSend(coid, &msg, sizeof(msg), NULL, 0) == -1){
         perror("worker: MsgSend failed");
         break;
      }
      usleep(500000); // 500 ms heartbeat interval
   }
   name_close(coid);
   return EXIT_SUCCESS;
}