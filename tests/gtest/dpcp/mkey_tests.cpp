/*
 * SPDX-FileCopyrightText: NVIDIA CORPORATION & AFFILIATES
 * Copyright (c) 2020-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
 * BSD-3-Clause
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "common/def.h"
#include "common/log.h"
#include "common/sys.h"
#include "common/base.h"

#include "dpcp_base.h"

using namespace dpcp;

class dpcp_mkey : /*public obj,*/ public dpcp_base {
protected:
    //	SetUp() {}
};

/**
 * @test dpcp_mkey.ti_dm01_Constructor
 * @brief
 *    Check direct-mkey constructor
 * @details
 */
TEST_F(dpcp_mkey, ti_dm01_Constructor)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    size_t length = 4096;
    uint8_t* buf = new (std::nothrow) uint8_t[length];
    ASSERT_NE(nullptr, buf);

    direct_mkey mk(ad, buf, length, (mkey_flags)0);

    void* addr;
    status ret = mk.get_address(addr);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(buf, addr);

    size_t len;
    ret = mk.get_length(len);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(len, length);

    uint32_t id = 0;
    ret = mk.get_id(id);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(0, id);

    int32_t num;
    ret = mk.get_mkey_num(num);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(0, num);

    delete[] buf;
    delete ad;
}
/**
 * @test dpcp_mkey.ti_dm02_get_address
 * @brief
 *    Check direct_mkey::get_address method
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_dm02_get_address)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    void* buf = nullptr;
    direct_mkey mk(ad, buf, 0, (mkey_flags)0);

    void* addr;
    status ret = mk.get_address(addr);
    ASSERT_EQ(DPCP_ERR_NO_MEMORY, ret);
    ASSERT_EQ(nullptr, addr);
    ASSERT_EQ(buf, addr);

    delete ad;
}
/**
 * @test dpcp_mkey.ti_dm03_get_length
 * @brief
 *    Check direct_mkey::get_length method
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_dm03_get_length)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    void* buf = nullptr;
    size_t length = 0;
    direct_mkey mk(ad, buf, length, (mkey_flags)0);

    size_t len;
    status ret = mk.get_length(len);
    ASSERT_EQ(DPCP_ERR_OUT_OF_RANGE, ret);
    ASSERT_EQ(0, len);
    ASSERT_EQ(len, length);

    delete ad;
}

/**
 * @test dpcp_mkey.ti_dm04_reg_umem
 * @brief
 *    Check direct_mkey::reg_umem method
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_dm04_reg_mem)
{
    status ret;
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    size_t length = 4096;
    uint8_t* buf = new (std::nothrow) uint8_t[length];
    ASSERT_NE(nullptr, buf);

    direct_mkey mk(ad, buf, length, (mkey_flags)0);

    void* pd;
    ret = ad->get_ibv_pd(pd);
    ASSERT_EQ(DPCP_OK, ret);

    ret = mk.reg_mem(pd);
    ASSERT_EQ(DPCP_OK, ret);

    delete[] buf;
    delete ad;
}
/**
 * @test dpcp_mkey.ti_dm05_create
 * @brief
 *    Check direct_mkey::reg_umem method
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_dm05_create)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    status ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    size_t length = 4096;
    uint8_t* buf = new (std::nothrow) uint8_t[length];
    ASSERT_NE(nullptr, buf);

    direct_mkey mk(ad, buf, length, (mkey_flags)0);

    void* pd;
    ret = ad->get_ibv_pd(pd);
    ASSERT_EQ(DPCP_OK, ret);

    ret = mk.reg_mem(pd);
    ASSERT_EQ(DPCP_OK, ret);

    // check mkey numbers
    int32_t old_num;
    ret = mk.get_mkey_num(old_num);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(0, old_num);

    // check old mkey id
    uint32_t old_id;
    ret = mk.get_id(old_id);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(0, old_num);

    // create
    ret = mk.create();
    ASSERT_EQ(DPCP_OK, ret);

    // check new mkey id
    uint32_t new_id;
    ret = mk.get_id(new_id);
    ASSERT_EQ(DPCP_OK, ret);
//    ASSERT_NE(new_id, old_id);

    // check mkey numbers
    int32_t new_num;
    ret = mk.get_mkey_num(new_num);
    ASSERT_EQ(DPCP_OK, ret);
//    ASSERT_NE(old_num, new_num);
//    ASSERT_EQ(1, new_num);

    log_trace("mkey_nums old: %d new: %d ids old: 0x%x new: 0x%x\n", old_num, new_num, old_id,
              new_id);

    delete[] buf;
    delete ad;
}

#ifdef GPU_DIRECT

#include <cuda.h>
#include <cuda_runtime_api.h>

void* allocate_buffer_gpu(const size_t size)
{
    uint64_t addr;
    void* ptr;

    CUdeviceptr buffer;

    /* These settings are good for 1 GPU */
    int whichDevice, count = 0, value = 0xFF;
    CUdevice dev;
    CUcontext dev_ctx;

    cuInit(0);
    int dev_id = 1; // get_gpu_direct();
    cuDeviceGet(&dev, dev_id);
    cuDevicePrimaryCtxRetain(&dev_ctx, dev);
    cuCtxSetCurrent(dev_ctx);

    CUdeviceptr d_A;
    cuMemAlloc(&d_A, size);

    ptr = reinterpret_cast<void*>(d_A);

    return ptr;
}

TEST_F(dpcp_mkey, ti_dm06_reg_GPU_mem)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    const size_t size = 4096 * 56320;
    uint8_t* buf = (uint8_t*)allocate_buffer_gpu(size);
    ASSERT_NE(nullptr, buf);

    ibv_context* ibv_ctx = (ibv_context*)ad->get_ibv_context();
    ASSERT_NE(nullptr, ibv_ctx);

    struct ibv_pd* pd = ibv_alloc_pd(ibv_ctx);
    ASSERT_NE(nullptr, pd);

    direct_mkey* mk = new direct_mkey(ad, buf, size, (mkey_flags)0);

    uint32_t old_id;
    status ret = mk->get_id(old_id);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(0, old_id);

    ret = mk->reg_mem(pd);
    ASSERT_EQ(DPCP_OK, ret);

    ret = mk->get_id(old_id);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_NE(0, old_id);

    cuMemFree((CUdeviceptr)buf);
    delete mk;
    delete ad;
}
#endif // GPU_DIRECT

static mkey_flags base_key_flags(adapter* ad)
{
    // On an adapter that reports relaxed_ordering_only, a base key needs relaxed
    // ordering for write accesses. The helper then requests each direction that the
    // adapter reports, which the verbs registration path accepts.
    adapter_hca_capabilities caps = {};
    unsigned flags = MKEY_NONE;
    if (ad && DPCP_OK == ad->get_hca_capabilities(caps) && caps.relaxed_ordering_only) {
        flags |= MKEY_RELAXED_ORDERING_WRITE;
        if (caps.relaxed_ordering_read || caps.relaxed_ordering_read_pci_enabled) {
            flags |= MKEY_RELAXED_ORDERING_READ;
        }
    }
    return static_cast<mkey_flags>(flags);
}

void prepare_bbs1(adapter* ad, pattern_mkey_bb mem_bb[1], uint8_t*& dat_buf,
                  const int32_t strides_num)
{
    const int32_t dat_stride_sz = 512;
    const int32_t dat_len = 512;
    size_t dat_buf_sz = strides_num * dat_stride_sz;
    dat_buf = new (std::nothrow) uint8_t[dat_buf_sz];
    ASSERT_NE(nullptr, dat_buf);

    direct_mkey* dat_mk = nullptr;
    status ret = ad->create_direct_mkey(dat_buf, dat_buf_sz, base_key_flags(ad), dat_mk);
    ASSERT_EQ(DPCP_OK, ret);
    // prepare memory descriptor
    mem_bb[0].m_key = dat_mk;
    mem_bb[0].m_stride_sz = dat_stride_sz;
    mem_bb[0].m_length = dat_len;
}

void release_bbs1(pattern_mkey_bb mem_bb[1], uint8_t* dat_buf)
{
    delete mem_bb[0].m_key;
    delete[] dat_buf;
}

/**
 * @test dpcp_mkey.ti_pm01_create_indirect
 * @brief
 *    Check pattern_mkey::create method with indirect mkey
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_pm01_create_indirect)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    status ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    errno = 0;
    const int32_t strides_num = 256;
    pattern_mkey_bb mem_bb[1];
    uint8_t* dat_buf = nullptr;
    prepare_bbs1(ad, mem_bb, dat_buf, strides_num);

    pattern_mkey mk(ad, dat_buf, MKEY_NONE, strides_num, 1, mem_bb);

    // create
    ret = mk.create();
    ASSERT_EQ(DPCP_OK, ret);

    // check new mkey id
    uint32_t new_id;
    ret = mk.get_id(new_id);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_NE((uint32_t)0, new_id);

    log_trace("pattern mkey id: 0x%x\n", new_id);

    release_bbs1(mem_bb, dat_buf);

    delete ad;
}

void prepare_bbs2(adapter* ad, pattern_mkey_bb mem_bb[2], uint8_t*& dat_buf, uint8_t*& hdr_buf,
                  const int32_t strides_num)
{
    const int32_t hdr_stride_sz = 16;
    const int32_t hdr_len = 14;
    size_t hdr_buf_sz = strides_num * hdr_stride_sz;
    hdr_buf = new (std::nothrow) uint8_t[hdr_buf_sz];
    ASSERT_NE(nullptr, hdr_buf);

    direct_mkey* hdr_mk = nullptr;
    status ret = ad->create_direct_mkey(hdr_buf, hdr_buf_sz, base_key_flags(ad), hdr_mk);
    ASSERT_EQ(DPCP_OK, ret);

    const int32_t dat_stride_sz = 512;
    const int32_t dat_len = 512;
    size_t dat_buf_sz = strides_num * dat_stride_sz;
    dat_buf = new (std::nothrow) uint8_t[dat_buf_sz];
    ASSERT_NE(nullptr, dat_buf);

    direct_mkey* dat_mk = nullptr;
    ret = ad->create_direct_mkey(dat_buf, dat_buf_sz, base_key_flags(ad), dat_mk);
    ASSERT_EQ(DPCP_OK, ret);
    // prepare memory descriptor
    mem_bb[0].m_key = hdr_mk;
    mem_bb[0].m_stride_sz = hdr_stride_sz;
    mem_bb[0].m_length = hdr_len;

    mem_bb[1].m_key = dat_mk;
    mem_bb[1].m_stride_sz = dat_stride_sz;
    mem_bb[1].m_length = dat_len;
}

void release_bbs2(pattern_mkey_bb mem_bb[2], uint8_t* dat_buf, uint8_t* hdr_buf)
{
    delete mem_bb[0].m_key;
    delete mem_bb[1].m_key;
    delete[] dat_buf;
    delete[] hdr_buf;
}

/**
 * @test dpcp_mkey.ti_pm02_Constructor
 * @brief
 *    Check pattern-mkey constructor
 * @details
 */
TEST_F(dpcp_mkey, ti_pm02_Constructor)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    status ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    const int32_t strides_num = 256;
    pattern_mkey_bb mem_bb[2];
    uint8_t* hdr_buf = nullptr;
    uint8_t* dat_buf = nullptr;
    prepare_bbs2(ad, mem_bb, dat_buf, hdr_buf, strides_num);

    pattern_mkey mk(ad, hdr_buf, MKEY_NONE, strides_num, 2, mem_bb);

    size_t m_num;
    ret = mk.get_mkeys_num(m_num);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(2, m_num);

    ret = mk.get_stride_num(m_num);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(m_num, strides_num);

    size_t stride_sz = 0;
    ret = mk.get_stride_sz(stride_sz);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(stride_sz, mem_bb[0].m_length + mem_bb[1].m_length);

    size_t len;
    ret = mk.get_length(len);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(len, strides_num * stride_sz);

    release_bbs2(mem_bb, dat_buf, hdr_buf);
    delete ad;
}
/**
 * @test dpcp_mkey.ti_pm03_create
 * @brief
 *    Check pattern_mkey::create method
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_pm03_create)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    status ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    errno = 0;
    const int32_t strides_num = 256;
    pattern_mkey_bb mem_bb[2];
    uint8_t* hdr_buf = nullptr;
    uint8_t* dat_buf = nullptr;
    prepare_bbs2(ad, mem_bb, dat_buf, hdr_buf, strides_num);

    pattern_mkey mk(ad, hdr_buf, MKEY_NONE, strides_num, 2, mem_bb);

    // create
    ret = mk.create();
    ASSERT_EQ(DPCP_OK, ret);

    // check new mkey id
    uint32_t new_id;
    ret = mk.get_id(new_id);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_NE((uint32_t)0, new_id);

    log_trace("pattern mkey id: 0x%x\n", new_id);

    release_bbs2(mem_bb, dat_buf, hdr_buf);
    delete ad;
}

void prepare_bbs3(adapter* ad, pattern_mkey_bb mem_bb[3], uint8_t*& dat_buf, uint8_t*& hdr_buf,
                  uint8_t*& pad_buf, const int32_t strides_num)
{
    const int32_t hdr_stride_sz = 54;
    const int32_t hdr_len = 54;
    size_t hdr_buf_sz = strides_num * hdr_stride_sz;
    hdr_buf = new (std::nothrow) uint8_t[hdr_buf_sz];
    ASSERT_NE(nullptr, hdr_buf);

    direct_mkey* hdr_mk = nullptr;
    status ret = ad->create_direct_mkey(hdr_buf, hdr_buf_sz, base_key_flags(ad), hdr_mk);
    ASSERT_EQ(DPCP_OK, ret);

    const int32_t dat_stride_sz = 1220;
    const int32_t dat_len = 1220;
    size_t dat_buf_sz = strides_num * dat_stride_sz;
    dat_buf = new (std::nothrow) uint8_t[dat_buf_sz];
    ASSERT_NE(nullptr, dat_buf);

    direct_mkey* dat_mk = nullptr;
    ret = ad->create_direct_mkey(dat_buf, dat_buf_sz, base_key_flags(ad), dat_mk);
    ASSERT_EQ(DPCP_OK, ret);

    const int32_t pad_stride_sz = 774;
    const int32_t pad_len = 774;
    size_t pad_buf_sz = strides_num * pad_stride_sz;
    pad_buf = new (std::nothrow) uint8_t[pad_buf_sz];
    ASSERT_NE(nullptr, pad_buf);

    reserved_mkey* pad_mk = nullptr;
    ret = ad->create_reserved_mkey(MKEY_RESERVED_DUMP_AND_FILL, pad_buf, pad_buf_sz, (mkey_flags)0,
                                   pad_mk);
    ASSERT_EQ(DPCP_OK, ret);
    // prepare memory descriptor
    mem_bb[0].m_key = hdr_mk;
    mem_bb[0].m_stride_sz = hdr_stride_sz;
    mem_bb[0].m_length = hdr_len;

    mem_bb[1].m_key = dat_mk;
    mem_bb[1].m_stride_sz = dat_stride_sz;
    mem_bb[1].m_length = dat_len;

    mem_bb[2].m_key = pad_mk;
    mem_bb[2].m_stride_sz = pad_stride_sz;
    mem_bb[2].m_length = pad_len;
}

void release_bbs3(pattern_mkey_bb mem_bb[3], uint8_t* dat_buf, uint8_t* hdr_buf, uint8_t* pad_buf)
{
    delete mem_bb[0].m_key;
    delete mem_bb[1].m_key;
    delete mem_bb[2].m_key;
    delete[] pad_buf;
    delete[] dat_buf;
    delete[] hdr_buf;
}
/**
 * @test dpcp_mkey.ti_pm04_create_pad
 * @brief
 *    Check pattern_mkey::create method with padding template
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_pm04_create_pad)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    status ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    errno = 0;
    const int32_t strides_num = 256;
    pattern_mkey_bb mem_bb[3];
    uint8_t* hdr_buf = nullptr;
    uint8_t* dat_buf = nullptr;
    uint8_t* pad_buf = nullptr;
    prepare_bbs3(ad, mem_bb, dat_buf, hdr_buf, pad_buf, strides_num);

    pattern_mkey mk(ad, hdr_buf, MKEY_NONE, strides_num, 3, mem_bb);

    // create
    ret = mk.create();
    ASSERT_EQ(DPCP_OK, ret);

    // check new mkey id
    uint32_t new_id;
    ret = mk.get_id(new_id);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_NE((uint32_t)0, new_id);

    log_trace("pattern mkey id: 0x%x\n", new_id);

    release_bbs3(mem_bb, dat_buf, hdr_buf, pad_buf);
    delete ad;
}
/**
 * @test dpcp_mkey.ti_rm01_create
 * @brief
 *    Check ref_mkey::create create method
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_rm01_create_full)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    status ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    size_t length = 4096;
    uint8_t* buf = new (std::nothrow) uint8_t[length];
    ASSERT_NE(nullptr, buf);

    direct_mkey parent(ad, buf, length, (mkey_flags)0);

    void* pd;
    ret = ad->get_ibv_pd(pd);
    ASSERT_EQ(DPCP_OK, ret);

    ret = parent.reg_mem(pd);
    ASSERT_EQ(DPCP_OK, ret);

    ret = parent.create();
    ASSERT_EQ(DPCP_OK, ret);

    uint32_t parent_id;
    ret = parent.get_id(parent_id);
    ASSERT_EQ(DPCP_OK, ret);

    uint32_t id;
    void* addr;
    size_t len;
    mkey_flags flags;

    // reference the whole memory region
    ref_mkey ref(ad, buf, length);
    // create
    ret = ref.create(&parent);
    ASSERT_EQ(DPCP_OK, ret);
    // check id
    ret = ref.get_id(id);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(id, parent_id);
    // check address
    ret = ref.get_address(addr);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(addr, buf);
    // check length
    ret = ref.get_length(len);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(len, length);
    // check address
    ret = ref.get_flags(flags);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(flags, (mkey_flags)0);

    delete[] buf;
    delete ad;
}
/**
 * @test dpcp_mkey.ti_rm02_create_range
 * @brief
 *    Check ref_mkey::create create method (out of range)
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_rm02_create_range)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    status ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    size_t length = 4096;
    uint8_t* buf = new (std::nothrow) uint8_t[length];
    ASSERT_NE(nullptr, buf);

    direct_mkey parent(ad, buf, length, (mkey_flags)0);

    void* pd;
    ret = ad->get_ibv_pd(pd);
    ASSERT_EQ(DPCP_OK, ret);

    ret = parent.reg_mem(pd);
    ASSERT_EQ(DPCP_OK, ret);

    ret = parent.create();
    ASSERT_EQ(DPCP_OK, ret);

    uint32_t parent_id;
    ret = parent.get_id(parent_id);
    ASSERT_EQ(DPCP_OK, ret);

    // start is out of region
    ref_mkey ref_left(ad, buf - 1, length);
    ret = ref_left.create(&parent);
    ASSERT_EQ(DPCP_ERR_OUT_OF_RANGE, ret);

    // end is out of region
    ref_mkey ref_right(ad, buf + 1, length);
    ret = ref_right.create(&parent);
    ASSERT_EQ(DPCP_ERR_OUT_OF_RANGE, ret);

    delete[] buf;
    delete ad;
}
/**
 * @test dpcp_mkey.ti_rm03_create_badarg
 * @brief
 *    Check ref_mkey::create create method (bad arguments)
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_rm03_create_badarg)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    status ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    size_t length = 4096;
    uint8_t* buf = new (std::nothrow) uint8_t[length];
    ASSERT_NE(nullptr, buf);

    direct_mkey parent(ad, buf, length, (mkey_flags)0);

    void* pd;
    ret = ad->get_ibv_pd(pd);
    ASSERT_EQ(DPCP_OK, ret);

    ret = parent.reg_mem(pd);
    ASSERT_EQ(DPCP_OK, ret);

    ret = parent.create();
    ASSERT_EQ(DPCP_OK, ret);

    uint32_t parent_id;
    ret = parent.get_id(parent_id);
    ASSERT_EQ(DPCP_OK, ret);

    // null parent
    ref_mkey ref_null_parent(ad, buf, length);
    ret = ref_null_parent.create(nullptr);
    ASSERT_EQ(DPCP_ERR_INVALID_PARAM, ret);

    // null address
    ref_mkey ref_null_addr(ad, nullptr, length);
    ret = ref_null_addr.create(&parent);
    ASSERT_EQ(DPCP_ERR_INVALID_PARAM, ret);

    // zero length
    ref_mkey ref_null_len(ad, buf, 0);
    ret = ref_null_len.create(&parent);
    ASSERT_EQ(DPCP_ERR_INVALID_PARAM, ret);

    delete[] buf;
    delete ad;
}

/**
 * @test dpcp_mkey.ti_em01_create_extern_key
 * @brief
 *    Check extern_key creation
 * @details
 * @note This test in a certain wey duplicates test {@link dpcp_adapter#ti_25_create_extern_mkey TEST_F(dpcp_adapter, ti_25_create_extern_mkey)}
 * @see dpcp_adapter#ti_25_create_extern_mkey
 */
TEST_F(dpcp_mkey, ti_em01_create_extern_key)
{
    auto* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    auto ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    const size_t length = 4096;
    auto* address = new (std::nothrow) uint8_t[length];
    ASSERT_NE(nullptr, address);

    direct_mkey* someRegisteredKey;
    ret = ad->create_direct_mkey(address, length, (mkey_flags)0, someRegisteredKey);
    ASSERT_EQ(DPCP_OK, ret);

    uint32_t expectedId;
    ret = someRegisteredKey->get_id(expectedId);
    ASSERT_EQ(DPCP_OK, ret);

    extern_mkey externKey(ad, address, length, expectedId);

    uint32_t receivedId;
    ret = externKey.get_id(receivedId);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(expectedId, receivedId);

    void* receivedAddr;
    ret = externKey.get_address(receivedAddr);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(address, receivedAddr);

    size_t receivedLength;
    ret = externKey.get_length(receivedLength);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(length, receivedLength);

    delete someRegisteredKey;
    delete[] address;
    delete ad;
}

////////////////////////////////////////////////////////////////////////
// crypto mkey tests.                                                 //
////////////////////////////////////////////////////////////////////////

/**
 * @brief Early-return from the current test when crypto_mkey::create() returns
 *        DPCP_ERR_NO_SUPPORT on an adapter that reports relaxed_ordering_only.
 *        A crypto_mkey has no relaxed ordering flag, and such an adapter can reject it.
 *        DPCP_OK is also a valid result on such an adapter.
 */
#define SKIP_IF_CRYPTO_MKEY_NO_SUPPORT(ad, caps, ret)                                              \
    do {                                                                                           \
        if ((caps).relaxed_ordering_only && DPCP_ERR_NO_SUPPORT == (ret)) {                        \
            log_info("crypto_mkey::create() returns DPCP_ERR_NO_SUPPORT on a "                     \
                     "relaxed_ordering_only adapter\n");                                           \
            delete (ad);                                                                           \
            return;                                                                                \
        }                                                                                          \
    } while (0)

/**
 * @test dpcp_mkey.ti_cm01_Constructor
 * @brief
 *    Check crypto-mkey constructor
 * @details
 */
TEST_F(dpcp_mkey, ti_cm01_Constructor)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);
    ad->open();

    adapter_hca_capabilities caps;
    status ret = ad->get_hca_capabilities(caps);
    ASSERT_EQ(DPCP_OK, ret);

    bool is_dek_supported = caps.general_object_types_encryption_key
        && caps.log_max_dek;
    if (!is_dek_supported) {
        log_trace("crypto_mkey is not supported \n");
        return;
    }

    crypto_mkey cm(ad, 4);

    ret = cm.create();
    SKIP_IF_CRYPTO_MKEY_NO_SUPPORT(ad, caps, ret);
    ASSERT_EQ(ret, DPCP_OK);

    delete ad;
}

/**
 * @test dpcp_mkey.ti_cm02_get_address
 * @brief
 *    Check crypto_mkey::get_address method
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_cm02_get_address)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);
    ad->open();

    adapter_hca_capabilities caps;
    status ret = ad->get_hca_capabilities(caps);
    ASSERT_EQ(DPCP_OK, ret);

    bool is_dek_supported = caps.general_object_types_encryption_key
        && caps.log_max_dek;
    if (!is_dek_supported) {
        log_trace("crypto_mkey is not supported \n");
        return;
    }

    crypto_mkey cm(ad, 4);

    ret = cm.create();
    SKIP_IF_CRYPTO_MKEY_NO_SUPPORT(ad, caps, ret);
    ASSERT_EQ(ret, DPCP_OK);

    void* addr;
    ret = cm.get_address(addr);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(nullptr, addr);

    delete ad;
}

/**
 * @test dpcp_mkey.ti_cm03_get_length
 * @brief
 *    Check crypto_mkey::get_length method
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_cm03_get_length)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);
    ad->open();

    adapter_hca_capabilities caps;
    status ret = ad->get_hca_capabilities(caps);
    ASSERT_EQ(DPCP_OK, ret);

    bool is_dek_supported = caps.general_object_types_encryption_key
        && caps.log_max_dek;
    if (!is_dek_supported) {
        log_trace("crypto_mkey is not supported \n");
        return;
    }

    crypto_mkey cm(ad, 4);

    ret = cm.create();
    SKIP_IF_CRYPTO_MKEY_NO_SUPPORT(ad, caps, ret);
    ASSERT_EQ(ret, DPCP_OK);

    size_t len;
    ret = cm.get_length(len);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(0, len);

    delete ad;
}

/**
 * @test dpcp_mkey.ti_cm04_get_id
 * @brief
 *    Check crypto_mkey get_id method
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_cm04_get_id)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);
    ad->open();

    adapter_hca_capabilities caps;
    status ret = ad->get_hca_capabilities(caps);
    ASSERT_EQ(DPCP_OK, ret);

    bool is_dek_supported = caps.general_object_types_encryption_key
        && caps.log_max_dek;
    if (!is_dek_supported) {
        log_trace("crypto_mkey is not supported \n");
        return;
    }

    crypto_mkey cm(ad, 4);

    ret = cm.create();
    SKIP_IF_CRYPTO_MKEY_NO_SUPPORT(ad, caps, ret);
    ASSERT_EQ(ret, DPCP_OK);

    uint32_t id = 0;
    ret = cm.get_id(id);
    ASSERT_EQ(ret, DPCP_OK);
    ASSERT_NE(id, 0);

    delete ad;
}

// Reads the two mkc relaxed ordering bits of an mkey back with QUERY_MKEY.
static void query_mkey_relaxed_ordering(obj& mk, uint32_t id, bool& ro_write, bool& ro_read)
{
    uint32_t in[DEVX_ST_SZ_DW(query_mkey_in)] = {};
    uint32_t out[DEVX_ST_SZ_DW(query_mkey_out)] = {};
    size_t outlen = sizeof(out);

    DEVX_SET(query_mkey_in, in, opcode, MLX5_CMD_OP_QUERY_MKEY);
    DEVX_SET(query_mkey_in, in, mkey_index, id >> 8);
    status ret = mk.query(in, sizeof(in), out, outlen);
    ASSERT_EQ(DPCP_OK, ret);
    ro_write = DEVX_GET(query_mkey_out, out, memory_key_mkey_entry.relaxed_ordering_write);
    ro_read = DEVX_GET(query_mkey_out, out, memory_key_mkey_entry.relaxed_ordering_read);
}

/**
 * @test dpcp_mkey.ti_cm05_get_flags
 * @brief
 *    Check crypto_mkey::get_flags method and the relaxed ordering bits of the
 *    created mkey
 * @details
 *    Needs a real adapter (HW only). The test reads the mkey back with
 *    QUERY_MKEY. Both relaxed ordering bits must be clear: the library sets no
 *    relaxed ordering for a crypto_mkey.
 */
TEST_F(dpcp_mkey, ti_cm05_get_flags)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);
    ad->open();

    adapter_hca_capabilities caps;
    status ret = ad->get_hca_capabilities(caps);
    ASSERT_EQ(DPCP_OK, ret);

    bool is_dek_supported = caps.general_object_types_encryption_key
        && caps.log_max_dek;
    if (!is_dek_supported) {
        log_trace("crypto_mkey is not supported \n");
        return;
    }

    crypto_mkey cm(ad, 4);

    ret = cm.create();
    SKIP_IF_CRYPTO_MKEY_NO_SUPPORT(ad, caps, ret);
    ASSERT_EQ(ret, DPCP_OK);

    dpcp::mkey_flags flags = MKEY_NONE;
    ret = cm.get_flags(flags);
    ASSERT_EQ(ret, DPCP_OK);
    ASSERT_EQ(flags, MKEY_ZERO_BASED);

    uint32_t id = 0;
    ret = cm.get_id(id);
    ASSERT_EQ(ret, DPCP_OK);

    bool ro_write = false;
    bool ro_read = false;
    ASSERT_NO_FATAL_FAILURE(query_mkey_relaxed_ordering(cm, id, ro_write, ro_read));
    ASSERT_FALSE(ro_write);
    ASSERT_FALSE(ro_read);

    delete ad;
}

/**
 * @test dpcp_mkey.ti_cm06_max_sge_bad_attr
 * @brief
 *    Check crypto_mkey::create
 * @details
 *
 */
TEST_F(dpcp_mkey, ti_cm06_max_sge_bad_attr)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);
    ad->open();

    adapter_hca_capabilities caps;
    status ret = ad->get_hca_capabilities(caps);
    ASSERT_EQ(DPCP_OK, ret);

    bool is_dek_supported = caps.general_object_types_encryption_key
        && caps.log_max_dek;
    if (!is_dek_supported) {
        log_trace("crypto_mkey is not supported \n");
        return;
    }

    crypto_mkey cm(ad, 5);

    ret = cm.create();
    ASSERT_NE(ret, DPCP_OK);

    delete ad;
}

/**
 * @test dpcp_mkey.ti_ro01_validate_no_request_no_caps
 * @brief
 *    Check mkey_validate_relaxed_ordering: no RO request, no RO caps.
 * @details
 *    Pure logic test, needs no device.
 */
TEST_F(dpcp_mkey, ti_ro01_validate_no_request_no_caps)
{
    adapter_hca_capabilities caps = {};

    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering(caps, MKEY_NONE));
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering(caps, MKEY_ZERO_BASED));
}

/**
 * @test dpcp_mkey.ti_ro02_validate_no_request_with_caps
 * @brief
 *    Check mkey_validate_relaxed_ordering: no RO request, RO caps present.
 * @details
 *    Pure logic test, needs no device.
 */
TEST_F(dpcp_mkey, ti_ro02_validate_no_request_with_caps)
{
    adapter_hca_capabilities caps = {};
    caps.relaxed_ordering_write = true;
    caps.relaxed_ordering_read = true;

    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering(caps, MKEY_NONE));
}

/**
 * @test dpcp_mkey.ti_ro03_validate_request_with_caps
 * @brief
 *    Check mkey_validate_relaxed_ordering: RO request, RO caps present.
 * @details
 *    Pure logic test, needs no device.
 */
TEST_F(dpcp_mkey, ti_ro03_validate_request_with_caps)
{
    adapter_hca_capabilities caps = {};
    caps.relaxed_ordering_write = true;
    caps.relaxed_ordering_read = true;

    mkey_flags both = static_cast<mkey_flags>(MKEY_RELAXED_ORDERING_WRITE |
                                              MKEY_RELAXED_ORDERING_READ);
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering(caps, MKEY_RELAXED_ORDERING_WRITE));
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering(caps, MKEY_RELAXED_ORDERING_READ));
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering(caps, both));
}

/**
 * @test dpcp_mkey.ti_ro04_validate_request_no_caps
 * @brief
 *    Check mkey_validate_relaxed_ordering: RO request, RO caps not reported.
 * @details
 *    Pure logic test, needs no device.
 */
TEST_F(dpcp_mkey, ti_ro04_validate_request_no_caps)
{
    adapter_hca_capabilities caps = {};

    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_validate_relaxed_ordering(caps, MKEY_RELAXED_ORDERING_WRITE));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_validate_relaxed_ordering(caps, MKEY_RELAXED_ORDERING_READ));

    // A single missing capability fails the combined request.
    adapter_hca_capabilities caps_write_only = {};
    caps_write_only.relaxed_ordering_write = true;
    mkey_flags both = static_cast<mkey_flags>(MKEY_RELAXED_ORDERING_WRITE |
                                              MKEY_RELAXED_ORDERING_READ);
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT, mkey_validate_relaxed_ordering(caps_write_only, both));

    // relaxed_ordering_read_pci_enabled does not satisfy a read request here.
    // CREATE_MKEY has no check of the live PCI relaxed ordering state.
    adapter_hca_capabilities caps_write_pci = {};
    caps_write_pci.relaxed_ordering_write = true;
    caps_write_pci.relaxed_ordering_read_pci_enabled = true;
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_validate_relaxed_ordering(caps_write_pci, MKEY_RELAXED_ORDERING_READ));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT, mkey_validate_relaxed_ordering(caps_write_pci, both));
    ASSERT_EQ(DPCP_OK,
              mkey_validate_relaxed_ordering(caps_write_pci, MKEY_RELAXED_ORDERING_WRITE));
}

/**
 * @test dpcp_mkey.ti_ro05_validate_relaxed_ordering_only
 * @brief
 *    Check mkey_validate_relaxed_ordering and
 *    mkey_validate_relaxed_ordering_verbs: relaxed_ordering_only rejects no
 *    request before the call.
 * @details
 *    Pure logic test, needs no device. The library sends a request without the
 *    write flag to an adapter that reports relaxed_ordering_only. ti_ro11 covers
 *    the status of such a request when it fails.
 */
TEST_F(dpcp_mkey, ti_ro05_validate_relaxed_ordering_only)
{
    adapter_hca_capabilities caps = {};
    caps.relaxed_ordering_write = true;
    caps.relaxed_ordering_read = true;
    caps.relaxed_ordering_only = true;

    mkey_flags both =
        static_cast<mkey_flags>(MKEY_RELAXED_ORDERING_WRITE | MKEY_RELAXED_ORDERING_READ);
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering(caps, MKEY_NONE));
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering(caps, MKEY_ZERO_BASED));
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering(caps, MKEY_RELAXED_ORDERING_READ));
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering(caps, MKEY_RELAXED_ORDERING_WRITE));
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering(caps, both));

    // The verbs validation also accepts a request without relaxed ordering flags.
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering_verbs(caps, MKEY_NONE));
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering_verbs(caps, MKEY_ZERO_BASED));
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering_verbs(caps, both));
}

/**
 * @test dpcp_mkey.ti_ro06_direct_mkey_relaxed_ordering
 * @brief
 *    Check direct_mkey creation with relaxed ordering request flags.
 * @details
 *    Needs a real adapter (HW only). The test returns early when the
 *    adapter reports no relaxed ordering capability.
 *    The request has each direction that the adapter reports. The test checks
 *    that create_direct_mkey() returns DPCP_OK and a non-zero id for it. When
 *    the adapter reports both directions, the test also checks that the verbs
 *    path rejects a request for one direction. On a build without
 *    IBV_ACCESS_RELAXED_ORDERING the test checks the DPCP_ERR_NO_SUPPORT
 *    status. The test does not read back the mkey bits: a verbs registration
 *    has no DEVX object to query. ti_ro04 and ti_ro08 cover the rejection
 *    logic without hardware.
 */
TEST_F(dpcp_mkey, ti_ro06_direct_mkey_relaxed_ordering)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    status ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    adapter_hca_capabilities caps;
    ret = ad->get_hca_capabilities(caps);
    ASSERT_EQ(DPCP_OK, ret);

    unsigned ro = 0;
    if (caps.relaxed_ordering_write) {
        ro |= MKEY_RELAXED_ORDERING_WRITE;
    }
    if (caps.relaxed_ordering_read || caps.relaxed_ordering_read_pci_enabled) {
        ro |= MKEY_RELAXED_ORDERING_READ;
    }
    if (0U == ro) {
        log_trace("adapter reports no relaxed ordering capability\n");
        delete ad;
        return;
    }

    size_t length = 4096;
    uint8_t* buf = new (std::nothrow) uint8_t[length];
    ASSERT_NE(nullptr, buf);

    direct_mkey* dmk = nullptr;
    ret = ad->create_direct_mkey(buf, length, static_cast<mkey_flags>(ro), dmk);
#ifdef HAVE_IBV_ACCESS_RELAXED_ORDERING
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_NE(nullptr, dmk);

    uint32_t id = 0;
    ret = dmk->get_id(id);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_NE(0U, id);

    delete dmk;

    if ((ro & MKEY_RELAXED_ORDERING_WRITE) && (ro & MKEY_RELAXED_ORDERING_READ)) {
        // The adapter reports both directions, so the verbs path rejects a
        // request for one direction. create_direct_mkey() deletes the mkey on a
        // failed registration.
        ret = ad->create_direct_mkey(buf, length, MKEY_RELAXED_ORDERING_WRITE, dmk);
        ASSERT_EQ(DPCP_ERR_NO_SUPPORT, ret);
    }
#else
    // A build without IBV_ACCESS_RELAXED_ORDERING rejects the relaxed ordering
    // request on the verbs registration path.
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT, ret);
#endif
    delete[] buf;
    delete ad;
}

/**
 * @test dpcp_mkey.ti_ro07_pattern_mkey_relaxed_ordering
 * @brief
 *    Check pattern_mkey creation with relaxed ordering request flags.
 * @details
 *    Needs a real adapter (HW only). The request has the write flag when the
 *    adapter reports relaxed_ordering_write, and the read flag when the adapter
 *    reports relaxed_ordering_read. The test returns early when the adapter
 *    reports neither. The test creates the pattern mkey, reads it back with
 *    QUERY_MKEY, and checks that no mkc relaxed ordering bit is set beyond
 *    the request.
 */
TEST_F(dpcp_mkey, ti_ro07_pattern_mkey_relaxed_ordering)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    status ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    adapter_hca_capabilities caps;
    ret = ad->get_hca_capabilities(caps);
    ASSERT_EQ(DPCP_OK, ret);

    unsigned ro = 0;
    if (caps.relaxed_ordering_write) {
        ro |= MKEY_RELAXED_ORDERING_WRITE;
    }
    if (caps.relaxed_ordering_read) {
        ro |= MKEY_RELAXED_ORDERING_READ;
    }
    if (0U == ro) {
        log_trace("adapter reports no relaxed ordering capability for CREATE_MKEY\n");
        delete ad;
        return;
    }

    errno = 0;
    const int32_t strides_num = 256;
    pattern_mkey_bb mem_bb[1];
    uint8_t* dat_buf = nullptr;
    ASSERT_NO_FATAL_FAILURE(prepare_bbs1(ad, mem_bb, dat_buf, strides_num));

    {
        // The scope destroys the pattern mkey before its base keys and the adapter.
        pattern_mkey mk(ad, dat_buf, static_cast<mkey_flags>(ro), strides_num, 1, mem_bb);

        ret = mk.create();
        ASSERT_EQ(DPCP_OK, ret);

        uint32_t new_id = 0;
        ret = mk.get_id(new_id);
        ASSERT_EQ(DPCP_OK, ret);
        ASSERT_NE((uint32_t)0, new_id);

        bool ro_write = false;
        bool ro_read = false;
        ASSERT_NO_FATAL_FAILURE(query_mkey_relaxed_ordering(mk, new_id, ro_write, ro_read));
        // Firmware decides relaxed ordering for an indirect mkey, so a
        // requested bit can read back as clear. An unrequested bit stays clear.
        ASSERT_LE(ro_write, !!(ro & MKEY_RELAXED_ORDERING_WRITE));
        ASSERT_LE(ro_read, !!(ro & MKEY_RELAXED_ORDERING_READ));
    }

    release_bbs1(mem_bb, dat_buf);
    delete ad;
}

/**
 * @test dpcp_mkey.ti_ro08_validate_verbs_one_direction
 * @brief
 *    Check mkey_validate_relaxed_ordering_verbs: a request for one direction.
 * @details
 *    Pure logic test, needs no device. Verbs has one relaxed ordering access
 *    flag for both directions. The verbs path rejects a request for one
 *    direction only when the adapter reports the capability of the other
 *    direction.
 */
TEST_F(dpcp_mkey, ti_ro08_validate_verbs_one_direction)
{
    mkey_flags both =
        static_cast<mkey_flags>(MKEY_RELAXED_ORDERING_WRITE | MKEY_RELAXED_ORDERING_READ);

    // The adapter reports relaxed_ordering_only and the write capability, and
    // reports no read capability. relaxed_ordering_only rejects no request.
    adapter_hca_capabilities caps_write = {};
    caps_write.relaxed_ordering_write = true;
    caps_write.relaxed_ordering_only = true;
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering_verbs(caps_write, MKEY_NONE));
    ASSERT_EQ(DPCP_OK,
              mkey_validate_relaxed_ordering_verbs(caps_write, MKEY_RELAXED_ORDERING_WRITE));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_validate_relaxed_ordering_verbs(caps_write, MKEY_RELAXED_ORDERING_READ));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT, mkey_validate_relaxed_ordering_verbs(caps_write, both));

    // The same capabilities without relaxed_ordering_only give the same results.
    caps_write.relaxed_ordering_only = false;
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering_verbs(caps_write, MKEY_NONE));
    ASSERT_EQ(DPCP_OK,
              mkey_validate_relaxed_ordering_verbs(caps_write, MKEY_RELAXED_ORDERING_WRITE));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_validate_relaxed_ordering_verbs(caps_write, MKEY_RELAXED_ORDERING_READ));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT, mkey_validate_relaxed_ordering_verbs(caps_write, both));

    // The adapter reports the write capability and a read capability.
    adapter_hca_capabilities caps_both = {};
    caps_both.relaxed_ordering_write = true;
    caps_both.relaxed_ordering_read = true;
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering_verbs(caps_both, MKEY_NONE));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_validate_relaxed_ordering_verbs(caps_both, MKEY_RELAXED_ORDERING_WRITE));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_validate_relaxed_ordering_verbs(caps_both, MKEY_RELAXED_ORDERING_READ));
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering_verbs(caps_both, both));

    // relaxed_ordering_read_pci_enabled counts as a reported read capability.
    adapter_hca_capabilities caps_both_pci = {};
    caps_both_pci.relaxed_ordering_write = true;
    caps_both_pci.relaxed_ordering_read_pci_enabled = true;
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_validate_relaxed_ordering_verbs(caps_both_pci, MKEY_RELAXED_ORDERING_WRITE));
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering_verbs(caps_both_pci, both));

    // The verbs path accepts relaxed_ordering_read_pci_enabled for a read request.
    // The CREATE_MKEY validation rejects the same request.
    adapter_hca_capabilities caps_read_pci = {};
    caps_read_pci.relaxed_ordering_read_pci_enabled = true;
    ASSERT_EQ(DPCP_OK,
              mkey_validate_relaxed_ordering_verbs(caps_read_pci, MKEY_RELAXED_ORDERING_READ));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_validate_relaxed_ordering(caps_read_pci, MKEY_RELAXED_ORDERING_READ));

    // The adapter reports a read capability and does not report the write
    // capability.
    adapter_hca_capabilities caps_read = {};
    caps_read.relaxed_ordering_read = true;
    ASSERT_EQ(DPCP_OK, mkey_validate_relaxed_ordering_verbs(caps_read, MKEY_NONE));
    ASSERT_EQ(DPCP_OK,
              mkey_validate_relaxed_ordering_verbs(caps_read, MKEY_RELAXED_ORDERING_READ));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_validate_relaxed_ordering_verbs(caps_read, MKEY_RELAXED_ORDERING_WRITE));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT, mkey_validate_relaxed_ordering_verbs(caps_read, both));
}

/**
 * @test dpcp_mkey.ti_ro10_direct_mkey_zero_based_relaxed_ordering
 * @brief
 *    Check direct_mkey creation with MKEY_ZERO_BASED together with relaxed
 *    ordering request flags.
 * @details
 *    Needs a real adapter (HW only). The test returns early when the adapter
 *    reports no relaxed ordering capability. The request has MKEY_ZERO_BASED
 *    and each direction that the adapter reports. The test checks the status,
 *    the id, the address and the flags of the mkey. It does not check that the
 *    registration is zero based: the mkey gives no access to that property.
 */
TEST_F(dpcp_mkey, ti_ro10_direct_mkey_zero_based_relaxed_ordering)
{
    adapter* ad = OpenAdapter();
    ASSERT_NE(nullptr, ad);

    status ret = ad->open();
    ASSERT_EQ(DPCP_OK, ret);

    adapter_hca_capabilities caps;
    ret = ad->get_hca_capabilities(caps);
    ASSERT_EQ(DPCP_OK, ret);

    unsigned ro = 0;
    if (caps.relaxed_ordering_write) {
        ro |= MKEY_RELAXED_ORDERING_WRITE;
    }
    if (caps.relaxed_ordering_read || caps.relaxed_ordering_read_pci_enabled) {
        ro |= MKEY_RELAXED_ORDERING_READ;
    }
    if (0U == ro) {
        log_trace("adapter reports no relaxed ordering capability\n");
        delete ad;
        return;
    }

    size_t length = 4096;
    uint8_t* buf = new (std::nothrow) uint8_t[length];
    ASSERT_NE(nullptr, buf);

    mkey_flags requested = static_cast<mkey_flags>(MKEY_ZERO_BASED | ro);
    direct_mkey* dmk = nullptr;
    ret = ad->create_direct_mkey(buf, length, requested, dmk);
#ifdef HAVE_IBV_ACCESS_RELAXED_ORDERING
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_NE(nullptr, dmk);

    uint32_t id = 0;
    ret = dmk->get_id(id);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_NE(0U, id);

    void* addr = nullptr;
    ret = dmk->get_address(addr);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(static_cast<void*>(buf), addr);

    mkey_flags flags = MKEY_NONE;
    ret = dmk->get_flags(flags);
    ASSERT_EQ(DPCP_OK, ret);
    ASSERT_EQ(requested, flags);

    delete dmk;
#else
    // A build without IBV_ACCESS_RELAXED_ORDERING rejects the relaxed ordering
    // request on the verbs registration path.
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT, ret);
#endif
    delete[] buf;
    delete ad;
}

/**
 * @test dpcp_mkey.ti_ro11_failure_status_relaxed_ordering_only
 * @brief
 *    Check mkey_relaxed_ordering_failure_status: the status of a failed mkey
 *    registration or create.
 * @details
 *    Pure logic test, needs no device. The status is DPCP_ERR_NO_SUPPORT only
 *    when the adapter reports relaxed_ordering_only and the request lacks the
 *    write flag. Each other failure keeps its status, and DPCP_OK stays DPCP_OK.
 *    A crypto_mkey has no flags parameter: its failed create is a request with
 *    MKEY_NONE.
 */
TEST_F(dpcp_mkey, ti_ro11_failure_status_relaxed_ordering_only)
{
    mkey_flags both =
        static_cast<mkey_flags>(MKEY_RELAXED_ORDERING_WRITE | MKEY_RELAXED_ORDERING_READ);
    mkey_flags zero_based_write =
        static_cast<mkey_flags>(MKEY_ZERO_BASED | MKEY_RELAXED_ORDERING_WRITE);

    adapter_hca_capabilities caps_only = {};
    caps_only.relaxed_ordering_write = true;
    caps_only.relaxed_ordering_read = true;
    caps_only.relaxed_ordering_only = true;

    // A failed request without the write flag gives DPCP_ERR_NO_SUPPORT.
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_relaxed_ordering_failure_status(caps_only, MKEY_NONE, DPCP_ERR_UMEM));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_relaxed_ordering_failure_status(caps_only, MKEY_ZERO_BASED, DPCP_ERR_CREATE));
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_relaxed_ordering_failure_status(caps_only, MKEY_RELAXED_ORDERING_READ,
                                                   DPCP_ERR_CREATE));
    // The arguments of a failed crypto_mkey create.
    ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
              mkey_relaxed_ordering_failure_status(caps_only, MKEY_NONE, DPCP_ERR_CREATE));

    // A failed request with the write flag keeps the status of the failure.
    ASSERT_EQ(DPCP_ERR_UMEM,
              mkey_relaxed_ordering_failure_status(caps_only, MKEY_RELAXED_ORDERING_WRITE,
                                                   DPCP_ERR_UMEM));
    ASSERT_EQ(DPCP_ERR_CREATE,
              mkey_relaxed_ordering_failure_status(caps_only, both, DPCP_ERR_CREATE));
    ASSERT_EQ(DPCP_ERR_CREATE,
              mkey_relaxed_ordering_failure_status(caps_only, zero_based_write, DPCP_ERR_CREATE));

    // DPCP_OK stays DPCP_OK.
    ASSERT_EQ(DPCP_OK, mkey_relaxed_ordering_failure_status(caps_only, MKEY_NONE, DPCP_OK));

    // Without relaxed_ordering_only a failed request keeps the status of the failure.
    adapter_hca_capabilities caps = {};
    ASSERT_EQ(DPCP_ERR_UMEM, mkey_relaxed_ordering_failure_status(caps, MKEY_NONE, DPCP_ERR_UMEM));
    caps.relaxed_ordering_write = true;
    caps.relaxed_ordering_read = true;
    ASSERT_EQ(DPCP_ERR_UMEM, mkey_relaxed_ordering_failure_status(caps, MKEY_NONE, DPCP_ERR_UMEM));
    ASSERT_EQ(DPCP_ERR_CREATE,
              mkey_relaxed_ordering_failure_status(caps, MKEY_RELAXED_ORDERING_READ,
                                                   DPCP_ERR_CREATE));
    // The arguments of a failed crypto_mkey create.
    ASSERT_EQ(DPCP_ERR_CREATE,
              mkey_relaxed_ordering_failure_status(caps, MKEY_NONE, DPCP_ERR_CREATE));
}

/**
 * @test dpcp_mkey.ti_ro13_direct_mkey_verbs_access
 * @brief
 *    Check direct_mkey_verbs_access: the verbs access flags of a direct_mkey
 *    registration.
 * @details
 *    Pure logic test, needs no device. MKEY_ZERO_BASED adds the verbs zero based
 *    access flag, also together with relaxed ordering flags. Each relaxed
 *    ordering request adds the one verbs relaxed ordering access flag. On a
 *    build without IBV_ACCESS_RELAXED_ORDERING the test checks the
 *    DPCP_ERR_NO_SUPPORT status of a relaxed ordering request.
 */
TEST_F(dpcp_mkey, ti_ro13_direct_mkey_verbs_access)
{
    const uint32_t base = 0x1;
    const uint32_t zero_based_access = IBV_ACCESS_ZERO_BASED;
    uint32_t access = 0;
    bool zero_based = true;

    // A request without mkey flags keeps the base access flags.
    ASSERT_EQ(DPCP_OK, direct_mkey_verbs_access(MKEY_NONE, base, access, zero_based));
    ASSERT_EQ(base, access);
    ASSERT_FALSE(zero_based);

    ASSERT_EQ(DPCP_OK, direct_mkey_verbs_access(MKEY_ZERO_BASED, base, access, zero_based));
    ASSERT_EQ(base | zero_based_access, access);
    ASSERT_TRUE(zero_based);

    const unsigned ro_requests[] = {MKEY_RELAXED_ORDERING_WRITE, MKEY_RELAXED_ORDERING_READ,
                                    MKEY_RELAXED_ORDERING_WRITE | MKEY_RELAXED_ORDERING_READ};
    for (unsigned ro : ro_requests) {
        mkey_flags request = static_cast<mkey_flags>(ro);
        mkey_flags request_zero_based = static_cast<mkey_flags>(MKEY_ZERO_BASED | ro);
#ifdef HAVE_IBV_ACCESS_RELAXED_ORDERING
        const uint32_t ro_access = IBV_ACCESS_RELAXED_ORDERING;

        ASSERT_EQ(DPCP_OK, direct_mkey_verbs_access(request, base, access, zero_based));
        ASSERT_EQ(base | ro_access, access);
        ASSERT_FALSE(zero_based);

        // MKEY_ZERO_BASED together with a relaxed ordering flag is a zero based
        // registration.
        ASSERT_EQ(DPCP_OK,
                  direct_mkey_verbs_access(request_zero_based, base, access, zero_based));
        ASSERT_EQ(base | zero_based_access | ro_access, access);
        ASSERT_TRUE(zero_based);
#else
        ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
                  direct_mkey_verbs_access(request, base, access, zero_based));
        ASSERT_EQ(DPCP_ERR_NO_SUPPORT,
                  direct_mkey_verbs_access(request_zero_based, base, access, zero_based));
#endif
    }
}
