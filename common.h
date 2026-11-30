#ifndef QUICKHELP_COMMON_H
#define QUICKHELP_COMMON_H

#include <stdint.h>
#include <sys/neutrino.h>
#include <sys/iomsg.h>

#define ATTACH_POINT "quickhelp_supervisor"
#define WORKER_PATH "/tmp/worker"
#define MSG_HEARTBEAT (_IO_MAX + 1)

typedef struct{
   uint16_t type;
   uint16_t subtype;
   int32_t worker_pid;
   uint32_t seq;
   float temp_c;
   float voltage_v;
}heartbeat_msg_t;

typedef union{
   struct _pulse pulse;
   uint16_t type;
   heartbeat_msg_t hb;
}qh_msg_t;

#endif