/**
  ******************************************************************************
  * @file    rx_data_queue.c
  * @author  HK32F030M_SDK
  * @brief   环形缓冲区（节点队列）源码
  * @note    根据官方例程 "08 USART1环形队列" 移植
  ******************************************************************************
  */

#include "rx_data_queue.h"

/* 实例化节点数据类型 */
QUEUE_DATA_TYPE  node_data[QUEUE_NODE_NUM];
/* 实例化队列类型 */
QueueBuffer rx_queue;

/* 队列缓冲区的内存池（__ALIGN_END 在 GCC 下展开为 __attribute__((aligned(4)))） */
char node_buff[QUEUE_NODE_NUM][QUEUE_NODE_DATA_LEN] __ALIGN_END;

/* 环形缓冲队列 */

/**
  * @brief  初始化缓冲队列
  * @param  cb：缓冲队列结构体
  * @param  size：缓冲队列的元素个数
  */
void cbInit(QueueBuffer* cb, int size)
{
  cb->size  = size;              /* maximum number of elements */
  cb->read  = 0;                 /* index of oldest element */
  cb->write = 0;                 /* index at which to write new element */
}

/**
  * @brief  判断缓冲队列是(1)否(0)已满
  * @param  cb：缓冲队列结构体
  */
int cbIsFull(QueueBuffer* cb)
{
  return cb->write == (cb->read ^ cb->size); /* This inverts the most significant bit of read before comparison */
}

/**
  * @brief  判断缓冲队列是(1)否(0)全空
  * @param  cb：缓冲队列结构体
  */
int cbIsEmpty(QueueBuffer* cb)
{
  return cb->write == cb->read;
}

/**
  * @brief  对缓冲队列的指针加 1
  * @param  cb：缓冲队列结构体
  * @param  p：要加 1 的指针
  * @return 返回加 1 的结果
  */
int cbIncr(QueueBuffer* cb, int p)
{
  return (p + 1) & (2 * cb->size - 1); /* read and write pointers incrementation is done modulo 2*size */
}

/**
  * @brief  获取可写入的缓冲区指针
  * @param  cb：缓冲队列结构体
  * @return 可进行写入的缓冲区指针
  * @note   得到指针后可进入写入操作，写完数据时应调用 cbWriteFinish 对写指针加 1
  */
QUEUE_DATA_TYPE* cbWrite(QueueBuffer* cb)
{
  if (cbIsFull(cb)) /* full, overwrite moves read pointer */
  {
    return NULL;
  }
  else
  {
    /* 当 write 和 write_using 相等时，表示上一个缓冲区已写入完毕，需要对写指针加 1 */
    if (cb->write == cb->write_using)
    {
      cb->write_using = cbIncr(cb, cb->write); /* 未满，则增加 1 */
    }
  }
  return cb->elems[cb->write_using & (cb->size - 1)];
}

/**
  * @brief  数据写入完毕，更新写指针到缓冲结构体
  * @param  cb：缓冲队列结构体
  */
void cbWriteFinish(QueueBuffer* cb)
{
  cb->write = cb->write_using;
}

/**
  * @brief  获取可读取的缓冲区指针
  * @param  cb：缓冲队列结构体
  * @return 可进行读取的缓冲区指针
  * @note   读取完数据时，应调用 cbReadFinish 对读指针加 1
  */
QUEUE_DATA_TYPE* cbRead(QueueBuffer* cb)
{
  if (cbIsEmpty(cb))
    return NULL;

  /* 当 read 和 read_using 相等时，表示上一个缓冲区已读取完毕，需要对读指针加 1 */
  if (cb->read == cb->read_using)
    cb->read_using = cbIncr(cb, cb->read);

  return cb->elems[cb->read_using & (cb->size - 1)];
}

/**
  * @brief  数据读取完毕，更新读指针到缓冲结构体
  * @param  cb：缓冲队列结构体
  */
void cbReadFinish(QueueBuffer* cb)
{
  /* 重置当前读完的数据节点的长度 */
  cb->elems[cb->read_using & (cb->size - 1)]->len = 0;

  cb->read = cb->read_using;
}

/**
  * @brief  缓冲队列初始化，分配内存
  * @param  无
  * @retval 无
  */
void rx_queue_init(void)
{
  uint32_t i = 0;

  memset(node_data, 0, sizeof(node_data));

  /* 初始化缓冲队列 */
  cbInit(&rx_queue, QUEUE_NODE_NUM);

  for (i = 0; i < QUEUE_NODE_NUM; i++)
  {
    node_data[i].head = node_buff[i];

    /* 初始化队列缓冲指针，指向实际的内存 */
    rx_queue.elems[i] = &node_data[i];

    memset(node_data[i].head, 0, QUEUE_NODE_DATA_LEN);
  }
}

/**
  * @brief  往队列中写入数据的样例
  */
void push_data_to_queue(char* src_dat, uint16_t src_len)
{
  QUEUE_DATA_TYPE* data_p;
  uint8_t i;

  for (i = 0; i < src_len; i++)
  {
    /* 获取写缓冲区指针，准备写入新数据 */
    data_p = cbWrite(&rx_queue);

    if (data_p != NULL) /* 若缓冲队列未满，开始传输 */
    {
      /* 往缓冲区写入数据 */
      *(data_p->head + i) = src_dat[i];
      data_p->len++;
    }
    else return;
  }

  /* 写入缓冲区完毕 */
  cbWriteFinish(&rx_queue);
}

/**
  * @brief  从队列中取数据的样例
  */
void pull_data_from_queue(void)
{
  QUEUE_DATA_TYPE* rx_data;

  /* 从缓冲区读取数据，进行处理 */
  rx_data = cbRead(&rx_queue);

  if (rx_data != NULL) /* 缓冲队列非空 */
  {
    /* 加上字符串结束符，方便直接输出字符串 */
    *(rx_data->head + rx_data->len) = '\0';

    QUEUE_DEBUG("接收到的数据：%s", rx_data->head);
    QUEUE_DEBUG_ARRAY((uint8_t*)rx_data->head, rx_data->len);

    /* 使用完数据必须调用 cbReadFinish 更新读指针 */
    cbReadFinish(&rx_queue);
  }
}
