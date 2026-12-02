#ifndef _FDB_CFG_H_
#define _FDB_CFG_H_

#define FDB_USING_KVDB
#define FDB_USING_FAL_MODE

/* STM32G4 标准 double-word 编程粒度：64 bit */
#define FDB_WRITE_GRAN 64

/* 只存参数时不定义 FDB_USING_TSDB。
 * 如果要用 TSDB，再定义它并配置对应分区。
 */
#define FDB_DEBUG_ENABLE

/* 如有自己的串口日志函数，可在这里替换 printf。 */
/* #define FDB_PRINT(...) app_log(__VA_ARGS__) */

#endif /* _FDB_CFG_H_ */
