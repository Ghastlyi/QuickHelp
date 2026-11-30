#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <process.h>
#include <sys/dispatch.h>
#include <sys/syspage.h>
#include "common.h"

static volatile sig_atomic_t g_running = 1;

static void handle_sigint(int sig){
   (void)sig;
   g_running = 0;
}

static pid_t spawn_worker(void){
   pid_t pid = spawnl(P_NOWAITO, WORKER_PATH, "worker", NULL);
   if (pid == -1){
      perror("[QuickHelp] spawnl failed");
   }
   return pid;
}

int main(void){
   struct sigaction sa = {0};
   sa.sa_handler = handle_sigint;
   sigaction(SIGINT, &sa, NULL);
   name_attach_t *attach = name_attach(NULL, ATTACH_POINT, 0);
   if (attach == NULL){
      perror("[QuickHelp] name_attach failed");
      return EXIT_FAILURE;
   }
   uint64_t cps = SYSPAGE_ENTRY(qtime)->cycles_per_sec;
   uint64_t t_crash = 0;
   int recovering = 0;
   int restart_count = 0;
   printf("[QuickHelp] Supervisor online (PID %d). Spawning worker...\n", getpid());
   pid_t worker_pid = spawn_worker();
   if (worker_pid == -1){
      name_detach(attach, 0);
      return EXIT_FAILURE;
   }

   qh_msg_t msg;
   while (g_running){
      int rcvid = MsgReceive(attach->chid, &msg, sizeof(msg), NULL);
      if (rcvid == -1){
         if (errno == EINTR)
            break; // Clean Ctrl+C exit
         perror("[QuickHelp] MsgReceive error");
         continue;
      }

      if (rcvid == 0){
         // QNX kernel pulse: instant notification when a client process dies
         if (msg.pulse.code == _PULSE_CODE_DISCONNECT){
            t_crash = ClockCycles();
            ConnectDetach(msg.pulse.scoid);
            restart_count++;
            recovering = 1;

            pid_t dead_pid = worker_pid;
            worker_pid = spawn_worker();
            uint64_t t_spawned = ClockCycles();

            double spawn_ms = (double)(t_spawned - t_crash) * 1000.0 / (double)cps;
            printf("\n[ALERT] Worker PID %d CRASHED! Kernel disconnect detected.\n", dead_pid);
            printf("[HEAL ] Respawned worker PID %d in %.3f ms (Restart #%d)\n",
                   worker_pid, spawn_ms, restart_count);
         }
         continue;
      }

      // Accept client connections from name_open()
      if (msg.type == _IO_CONNECT){
         MsgReply(rcvid, EOK, NULL, 0);
         continue;
      }
      if (msg.type >= _IO_BASE && msg.type <= _IO_MAX){
         MsgError(rcvid, ENOSYS);
         continue;
      }

      // Process live sensor heartbeat
      if (msg.type == MSG_HEARTBEAT){
         if (recovering){
            uint64_t t_ready = ClockCycles();
            double total_ms = (double)(t_ready - t_crash) * 1000.0 / (double)cps;
            printf("[READY] New worker PID %d live! Full recovery: %.3f ms\n\n",
                   msg.hb.worker_pid, total_ms);
            recovering = 0;
         }
         printf("[HB] PID %d | Seq #%u | Temp: %.1f C | Volt: %.1f V\n",
                msg.hb.worker_pid, msg.hb.seq, msg.hb.temp_c, msg.hb.voltage_v);
         MsgReply(rcvid, EOK, NULL, 0);
      }
      else{
         MsgError(rcvid, ENOSYS);
      }
   }
   if (worker_pid > 0){
      kill(worker_pid, SIGTERM);
   }
   name_detach(attach, 0);
   printf("\n[QuickHelp] Supervisor shut down cleanly.\n");
   return EXIT_SUCCESS;
}