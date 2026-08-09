#include <string.h>
#include "fifo.h"

/*****************************************************************************
* @brief        init fifo
*
* @param[in]    fifo          fifo instance
* @param[in]    pool        memory pool address
* @param[in]    size        memory size in byte,
*                           must be power of 2 !!!
*
* @retval int               0:Success -1:Error
*****************************************************************************/
int fifo_init(fifo_t *fifo, void *pool, uint32_t size)
{
	if (NULL == fifo) {
		return -1;
	}

	if (NULL == pool) {
		return -1;
	}

	if ((size < 2) || (size & (size - 1))) {
		return -1;
	}

	fifo->in = 0;
	fifo->out = 0;
	fifo->mask = size - 1;
	fifo->pool = pool;

	return 0;
}

/*****************************************************************************
* @brief        reset fifo, clean all data,
*               should be add lock in multithread
*
* @param[in]    fifo          fifo instance
*
*****************************************************************************/
void fifo_reset(fifo_t *fifo)
{
	fifo->in = 0;
	fifo->out = 0;
}

/*****************************************************************************
* @brief        reset fifo, clean all data,
*               should be add lock in multithread,
*               in single read thread not need lock
*
* @param[in]    fifo          fifo instance
*
*****************************************************************************/
void fifo_reset_read(fifo_t *fifo)
{
	fifo->out = fifo->in;
}

/*****************************************************************************
* @brief        get fifo total size in byte
*
* @param[in]    fifo          fifo instance
*
* @retval uint32_t          total size in byte
*****************************************************************************/
uint32_t fifo_get_size(fifo_t *fifo)
{
	return fifo->mask + 1;
}

/*****************************************************************************
* @brief        get fifo used size in byte
*
* @param[in]    fifo          fifo instance
*
* @retval uint32_t          used size in byte
*****************************************************************************/
uint32_t fifo_get_used(fifo_t *fifo)
{
	return fifo->in - fifo->out;
}

/*****************************************************************************
* @brief        get fifo free size in byte
*
* @param[in]    fifo          fifo instance
*
* @retval uint32_t          free size in byte
*****************************************************************************/
uint32_t fifo_get_free(fifo_t *fifo)
{
	return (fifo->mask + 1) - (fifo->in - fifo->out);
}

/*****************************************************************************
* @brief        check if fifo is full
*
* @param[in]    fifo          fifo instance
*
* @retval true              full
* @retval false             not full
*****************************************************************************/
bool fifo_check_full(fifo_t *fifo)
{
	return fifo_get_used(fifo) > fifo->mask;
}

/*****************************************************************************
* @brief        check if fifo is empty
*
* @param[in]    fifo          fifo instance
*
* @retval true              empty
* @retval false             not empty
*****************************************************************************/
bool fifo_check_empty(fifo_t *fifo)
{
	return fifo->in == fifo->out;
}

/*****************************************************************************
* @brief        write one byte to fifo,
*               should be add lock in multithread,
*               in single write thread not need lock
*
* @param[in]    fifo          fifo instance
* @param[in]    byte        data
*
* @retval true              Success
* @retval false             fifo is full
*****************************************************************************/
bool fifo_write_byte(fifo_t *fifo, uint8_t byte)
{
	if (fifo_check_full(fifo)) {
		return false;
	}

	((uint8_t *)(fifo->pool))[fifo->in & fifo->mask] = byte;
	fifo->in++;
	return true;
}

/*****************************************************************************
* @brief        overwrite one byte to fifo, drop oldest data,
*               should be add lock always
*
* @param[in]    fifo          fifo instance
* @param[in]    byte        data
*
* @retval true              Success
* @retval false             always return true
*****************************************************************************/
bool fifo_overwrite_byte(fifo_t *fifo, uint8_t byte)
{
	if (fifo_check_full(fifo)) {
		fifo->out++;
	}

	((uint8_t *)(fifo->pool))[fifo->in & fifo->mask] = byte;
	fifo->in++;
	return true;
}

/*****************************************************************************
* @brief        peek one byte from fifo,
*               should be add lock in multithread,
*               in single read thread not need lock
*
* @param[in]    fifo          fifo instance
* @param[in]    byte        pointer to save data
*
* @retval true              Success
* @retval false             fifo is empty
*****************************************************************************/
bool fifo_peek_byte(fifo_t *fifo, uint8_t *byte)
{
	if (fifo_check_empty(fifo)) {
		return false;
	}

	*byte = ((uint8_t *)(fifo->pool))[fifo->out & fifo->mask];
	return true;
}

/*****************************************************************************
* @brief        read one byte from fifo,
*               should be add lock in multithread,
*               in single read thread not need lock
*
* @param[in]    fifo          fifo instance
* @param[in]    byte        pointer to save data
*
* @retval true              Success
* @retval false             fifo is empty
*****************************************************************************/
bool fifo_read_byte(fifo_t *fifo, uint8_t *byte)
{
	bool ret;
	ret = fifo_peek_byte(fifo, byte);
	fifo->out += ret;
	return ret;
}

/*****************************************************************************
* @brief        drop one byte from fifo,
*               should be add lock in multithread,
*               in single read thread not need lock
*
* @param[in]    fifo          fifo instance
*
* @retval true              Success
* @retval false             fifo is empty
*****************************************************************************/
bool fifo_drop_byte(fifo_t *fifo)
{
	if (fifo_check_empty(fifo)) {
		return false;
	}

	fifo->out += 1;
	return true;
}

/*****************************************************************************
* @brief        write data to fifo,
*               should be add lock in multithread,
*               in single write thread not need lock
*
* @param[in]    fifo          fifo instance
* @param[in]    data        data pointer
* @param[in]    size        size in byte
*
* @retval uint32_t          actual write size in byte
*****************************************************************************/
uint32_t fifo_write(fifo_t *fifo, void *data, uint32_t size)
{
	uint32_t unused;
	uint32_t offset;
	uint32_t remain;

	unused = (fifo->mask + 1) - (fifo->in - fifo->out);

	if (size > unused) {
		size = unused;
	}

	offset = fifo->in & fifo->mask;

	remain = fifo->mask + 1 - offset;
	remain = remain > size ? size : remain;

	memcpy(((uint8_t *)(fifo->pool)) + offset, data, remain);
	memcpy(fifo->pool, (uint8_t *)data + remain, size - remain);

	fifo->in += size;

	return size;
}

/*****************************************************************************
* @brief        write data to fifo,
*               should be add lock always
*
* @param[in]    fifo          fifo instance
* @param[in]    data        data pointer
* @param[in]    size        size in byte
*
* @retval uint32_t          actual write size in byte
*****************************************************************************/
uint32_t fifo_overwrite(fifo_t *fifo, void *data, uint32_t size)
{
	uint32_t unused;
	uint32_t offset;
	uint32_t remain;

	unused = (fifo->mask + 1) - (fifo->in - fifo->out);

	if (size > unused) {
		if (size > (fifo->mask + 1)) {
			size = fifo->mask + 1;
		}

		fifo->out += size - unused;
	}

	offset = fifo->in & fifo->mask;

	remain = fifo->mask + 1 - offset;
	remain = remain > size ? size : remain;

	memcpy(((uint8_t *)(fifo->pool)) + offset, data, remain);
	memcpy(fifo->pool, (uint8_t *)data + remain, size - remain);

	fifo->in += size;

	return size;
}

/*****************************************************************************
* @brief        peek data from fifo
*               should be add lock in multithread,
*               in single read thread not need lock
*
* @param[in]    fifo          fifo instance
* @param[in]    data        data pointer
* @param[in]    size        size in byte
*
* @retval uint32_t          actual peek size in byte
*****************************************************************************/
uint32_t fifo_peek(fifo_t *fifo, void *data, uint32_t size)
{
	uint32_t used;
	uint32_t offset;
	uint32_t remain;

	used = fifo->in - fifo->out;
	if (size > used) {
		size = used;
	}

	offset = fifo->out & fifo->mask;

	remain = fifo->mask + 1 - offset;
	remain = remain > size ? size : remain;

	memcpy(data, ((uint8_t *)(fifo->pool)) + offset, remain);
	memcpy((uint8_t *)data + remain, fifo->pool, size - remain);

	return size;
}

/*****************************************************************************
* @brief        read data from fifo
*               should be add lock in multithread,
*               in single read thread not need lock
*
* @param[in]    fifo          fifo instance
* @param[in]    data        data pointer
* @param[in]    size        size in byte
*
* @retval uint32_t          actual read size in byte
*****************************************************************************/
uint32_t fifo_read(fifo_t *fifo, void *data, uint32_t size)
{
	size = fifo_peek(fifo, data, size);
	fifo->out += size;
	return size;
}

/*****************************************************************************
* @brief        drop data from fifo
*               should be add lock in multithread,
*               in single read thread not need lock
*
* @param[in]    fifo          fifo instance
* @param[in]    size        size in byte
*
* @retval uint32_t          actual drop size in byte
*****************************************************************************/
uint32_t fifo_drop(fifo_t *fifo, uint32_t size)
{
	uint32_t used;

	used = fifo->in - fifo->out;
	if (size > used) {
		size = used;
	}

	fifo->out += size;
	return size;
}

/*****************************************************************************
* @brief        linear write setup, get write pointer and max linear size.
*
* @param[in]    fifo          fifo instance
* @param[in]    size        pointer to store max linear size in byte
*
* @retval void*             write memory pointer
*****************************************************************************/
void *fifo_linear_write_setup(fifo_t *fifo, uint32_t *size)
{
	uint32_t unused;
	uint32_t offset;
	uint32_t remain;

	unused = (fifo->mask + 1) - (fifo->in - fifo->out);

	offset = fifo->in & fifo->mask;

	remain = fifo->mask + 1 - offset;
	remain = remain > unused ? unused : remain;

	if (remain) {
		*size = remain;
		return ((uint8_t *)(fifo->pool)) + offset;
	} else {
		*size = unused - remain;
		return fifo->pool;
	}
}

/*****************************************************************************
* @brief        linear read setup, get read pointer and max linear size.
*
* @param[in]    fifo          fifo instance
* @param[in]    size        pointer to store max linear size in byte
*
* @retval void*
*****************************************************************************/
void *fifo_linear_read_setup(fifo_t *fifo, uint32_t *size)
{
	uint32_t used;
	uint32_t offset;
	uint32_t remain;

	used = fifo->in - fifo->out;

	offset = fifo->out & fifo->mask;

	remain = fifo->mask + 1 - offset;
	remain = remain > used ? used : remain;

	if (remain) {
		*size = remain;
		return ((uint8_t *)(fifo->pool)) + offset;
	} else {
		*size = used - remain;
		return fifo->pool;
	}
}

/*****************************************************************************
* @brief        linear write done, add write pointer only
*
* @param[in]    fifo          fifo instance
* @param[in]    size        write size in byte
*
* @retval uint32_t          actual write size in byte
*****************************************************************************/
uint32_t fifo_linear_write_done(fifo_t *fifo, uint32_t size)
{
	uint32_t unused;

	unused = (fifo->mask + 1) - (fifo->in - fifo->out);
	if (size > unused) {
		size = unused;
	}
	fifo->in += size;

	return size;
}

/*****************************************************************************
* @brief        linear read done, add read pointer only
*
* @param[in]    fifo          fifo instance
* @param[in]    size        read size in byte
*
* @retval uint32_t          actual read size in byte
*****************************************************************************/
uint32_t fifo_linear_read_done(fifo_t *fifo, uint32_t size)
{
	return fifo_drop(fifo, size);
}
