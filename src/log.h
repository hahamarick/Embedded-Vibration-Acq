#ifndef LOG_H_
#define LOG_H_

typedef enum {
	TYPE_ERROR,
	TYPE_SYSTEM,
	TYPE_RECORD,
	TYPE_TEST
}MESSAGE_TYPE;

int printf_log(char*message, MESSAGE_TYPE type);
int write_log(char*message, MESSAGE_TYPE type);

#endif /* LOG_H_ */