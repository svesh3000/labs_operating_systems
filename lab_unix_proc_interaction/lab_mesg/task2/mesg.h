#ifndef MESG_H
#define MESG_H

#define MAXBUFF 80
#define PERM 0666

#define REQUEST_TYPE 1L
#define RESPONSE_TYPE 2L

typedef struct
{
  long mtype;
  int reply_queue_id;
  char buff[MAXBUFF];
} Message;

#define MESSAGE_SIZE (sizeof(Message) - sizeof(long))

#endif
