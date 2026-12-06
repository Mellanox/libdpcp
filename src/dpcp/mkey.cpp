/*
 * SPDX-FileCopyrightText: NVIDIA CORPORATION & AFFILIATES
 * Copyright (c) 2019-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <atomic>

#include "utils/os.h"
#include "dpcp/internal.h"

#ifndef IBV_ACCESS_ZERO_BASED
#define IBV_ACCESS_ZERO_BASED (1 << 5)
#endif

namespace dpcp {

static std::atomic<int> g_mkey_cnt;

/*static*/
void mkey::init_mkeys(void)
{
    // it is analog of  std::atomic_init(&direct_mkey::g_mkey_cnt,0);
    // see https://gcc.gnu.org/bugzilla/show_bug.cgi?id=64658
    //  as bug is fixed on gcc4.9 only
    g_mkey_cnt.store(0, std::memory_order_relaxed);
    log_trace("g_mkey_cnt initialized\n");
}

status mkey::get_mkey_num(int& num)
{
    num = g_mkey_cnt.load();
    return DPCP_OK;
}

// Returns the adapter capabilities for a relaxed ordering decision. The value stays
// zeroed when get_hca_capabilities() gives no capabilities. Zeroed capabilities reject
// a request with a relaxed ordering flag and accept a request without one.
static adapter_hca_capabilities mkey_hca_caps(const adapter* ad)
{
    adapter_hca_capabilities caps = {};
    (void)ad->get_hca_capabilities(caps);
    return caps;
}

// Validates a relaxed ordering request. ro_read_reported tells if the adapter reports a
// read capability that the calling path accepts. The relaxed_ordering_only capability
// rejects no request here: mkey_failure_status() selects the status when the
// registration or the create of such a request fails.
static status mkey_validate_relaxed_ordering_caps(const adapter_hca_capabilities& caps,
                                                  mkey_flags flags, bool ro_read_reported)
{
    bool ro_write_requested = !!(flags & MKEY_RELAXED_ORDERING_WRITE);
    bool ro_read_requested = !!(flags & MKEY_RELAXED_ORDERING_READ);

    if (ro_write_requested && !caps.relaxed_ordering_write) {
        log_error("mkey relaxed ordering write requested but the adapter does not report the "
                  "relaxed_ordering_write capability\n");
        return DPCP_ERR_NO_SUPPORT;
    }
    if (ro_read_requested && !ro_read_reported) {
        log_error("mkey relaxed ordering read requested but the adapter does not report a "
                  "relaxed ordering read capability that this path accepts\n");
        return DPCP_ERR_NO_SUPPORT;
    }
    return DPCP_OK;
}

status mkey_validate_relaxed_ordering(const adapter_hca_capabilities& caps, mkey_flags flags)
{
    // CREATE_MKEY has no check of the live PCI relaxed ordering state, so a read request
    // needs relaxed_ordering_read.
    return mkey_validate_relaxed_ordering_caps(caps, flags, caps.relaxed_ordering_read);
}

status mkey_validate_relaxed_ordering_verbs(const adapter_hca_capabilities& caps, mkey_flags flags)
{
    // The kernel checks the live PCI relaxed ordering state for a verbs registration, so
    // relaxed_ordering_read_pci_enabled also counts as a reported read capability.
    bool ro_read_reported = caps.relaxed_ordering_read || caps.relaxed_ordering_read_pci_enabled;
    status ret = mkey_validate_relaxed_ordering_caps(caps, flags, ro_read_reported);
    if (DPCP_OK != ret) {
        return ret;
    }

    bool ro_write_requested = !!(flags & MKEY_RELAXED_ORDERING_WRITE);
    bool ro_read_requested = !!(flags & MKEY_RELAXED_ORDERING_READ);

    // Verbs has one relaxed ordering access flag for both directions, and the kernel can
    // relax each direction that the adapter reports. A request for one direction is thus
    // rejected when the adapter reports the capability of the other direction.
    if (ro_write_requested && !ro_read_requested && ro_read_reported) {
        log_error("mkey relaxed ordering request has the write flag only, and the verbs "
                  "registration can also relax read accesses on an adapter that reports a "
                  "relaxed ordering read capability\n");
        return DPCP_ERR_NO_SUPPORT;
    }
    if (ro_read_requested && !ro_write_requested && caps.relaxed_ordering_write) {
        log_error("mkey relaxed ordering request has the read flag only, and the verbs "
                  "registration can also relax write accesses on an adapter that reports the "
                  "relaxed ordering write capability\n");
        return DPCP_ERR_NO_SUPPORT;
    }
    return DPCP_OK;
}

status mkey_relaxed_ordering_failure_status(const adapter_hca_capabilities& caps, mkey_flags flags,
                                            status failure)
{
    if (DPCP_OK != failure && caps.relaxed_ordering_only &&
        !(flags & MKEY_RELAXED_ORDERING_WRITE)) {
        return DPCP_ERR_NO_SUPPORT;
    }
    return failure;
}

// Adapter overloads: fetch the capabilities and apply the matching check above.
static status mkey_validate_relaxed_ordering(const adapter* ad, mkey_flags flags)
{
    return mkey_validate_relaxed_ordering(mkey_hca_caps(ad), flags);
}

static status mkey_validate_relaxed_ordering_verbs(const adapter* ad, mkey_flags flags)
{
    return mkey_validate_relaxed_ordering_verbs(mkey_hca_caps(ad), flags);
}

// Returns the status of a failed registration or create of a direct_mkey, a pattern_mkey or
// a crypto_mkey. It logs a possible cause when the status changes to DPCP_ERR_NO_SUPPORT.
static status mkey_failure_status(const adapter* ad, mkey_flags flags, status failure)
{
    status ret = mkey_relaxed_ordering_failure_status(mkey_hca_caps(ad), flags, failure);
    if (ret != failure) {
        log_error("mkey registration or create failed on an adapter that reports the "
                  "relaxed_ordering_only capability. The request has no relaxed ordering for "
                  "write accesses. This is a possible cause\n");
    }
    return ret;
}

status direct_mkey_verbs_access(mkey_flags flags, uint32_t base_access, uint32_t& access,
                                bool& zero_based)
{
    access = base_access;
    zero_based = !!(flags & MKEY_ZERO_BASED);
    if (flags & (MKEY_RELAXED_ORDERING_WRITE | MKEY_RELAXED_ORDERING_READ)) {
#ifdef HAVE_IBV_ACCESS_RELAXED_ORDERING
        access |= IBV_ACCESS_RELAXED_ORDERING;
#else
        log_error("mkey relaxed ordering requested but this library build has no "
                  "IBV_ACCESS_RELAXED_ORDERING\n");
        return DPCP_ERR_NO_SUPPORT;
#endif
    }
    if (zero_based) {
        access |= IBV_ACCESS_ZERO_BASED;
    }
    return DPCP_OK;
}

direct_mkey::direct_mkey(adapter* ad, void* address, size_t length, mkey_flags flags)
    : mkey(ad->get_ctx())
    , m_adapter(ad)
    , m_umem(nullptr)
    , m_address(address)
    , m_ibv_mem(nullptr)
    , m_length(length)
    , m_flags(flags)
    , m_idx(0)
{
    log_trace("CTR dmk: adapter %p addr %p flags %u\n", m_adapter, m_address, (int)m_flags);
}

// Destroy is handled by kernel driver.
status direct_mkey::destroy()
{
    dcmd::ctx* ctx = m_adapter->get_ctx();
    if (nullptr == ctx) {
        return DPCP_ERR_NO_CONTEXT;
    }

    if (m_ibv_mem) {
        int err = ctx->ibv_dereg_mem_reg((struct ibv_mr*)m_ibv_mem);
        log_trace("d_mkey::dereg_mem idx 0x%x ibv_mr %p for %p status=%d, errno=%d\n", m_idx,
                  m_ibv_mem, this, err, errno);
        if (err) {
            return DPCP_ERR_NO_MEMORY;
        }
        m_ibv_mem = nullptr;
        return DPCP_OK;
    }
    status ret = obj::destroy();
    log_trace("d_mkey::destroy idx 0x%x umem %p for %p status=%d\n", m_idx, m_umem, this, ret);
    delete m_umem;
    return ret;
}

direct_mkey::~direct_mkey()
{
    destroy();
}

status direct_mkey::get_address(void*& address)
{
    address = m_address;
    if (nullptr == address) {
        return DPCP_ERR_NO_MEMORY;
    }
    return DPCP_OK;
}

status direct_mkey::get_length(size_t& len)
{
    len = m_length;
    if (0 == len) {
        return DPCP_ERR_OUT_OF_RANGE;
    }
    return DPCP_OK;
}

status direct_mkey::get_flags(mkey_flags& flags)
{
    flags = m_flags;
    return DPCP_OK;
}

status direct_mkey::get_id(uint32_t& id)
{
    id = m_idx;
    return DPCP_OK;
}

// Register UserMEMory
status direct_mkey::reg_mem(void* verbs_pd)
{
    dcmd::ctx* ctx = m_adapter->get_ctx();
    if (nullptr == ctx) {
        return DPCP_ERR_NO_CONTEXT;
    }

    if (nullptr == m_address) {
        return DPCP_ERR_NO_MEMORY;
    }

    if (0 == m_length) {
        return DPCP_ERR_OUT_OF_RANGE;
    }

    if (verbs_pd) {
        // create() returns early after a verbs registration, so this is the relaxed
        // ordering checkpoint for the verbs-backed path.
        status ro_status = mkey_validate_relaxed_ordering_verbs(m_adapter, m_flags);
        if (DPCP_OK != ro_status) {
            return ro_status;
        }
        uint32_t access = 0;
        bool zero_based = false;
        ro_status =
            direct_mkey_verbs_access(m_flags, ctx->ibv_get_access_flags(), access, zero_based);
        if (DPCP_OK != ro_status) {
            return ro_status;
        }
        struct ibv_mr* ibv_mem = nullptr;
        if (zero_based) {
            // MKEY_ZERO_BASE is broken in ibv_reg_mr() so using ibv_reg_mr_iova() instead.
            size_t page_sz = get_page_size();
            ibv_mem = ctx->ibv_reg_mem_reg_iova((ibv_pd*)verbs_pd, m_address, m_length,
                                                (uint64_t)m_address % page_sz, access);
            log_trace("direct_mkey::access %x is zero based, m_address: %p page size %zu\n", access,
                      m_address, page_sz);
        } else {
            ibv_mem = ctx->ibv_reg_mem_reg((ibv_pd*)verbs_pd, m_address, m_length, access);
        }
        if (nullptr == ibv_mem) {
            log_trace("direct_mkey::ibv_reg_mem failed: addr: %p len: %zd ibv_pd: %p ibv_mr: %p "
                      "errno: %d\n",
                      m_address, m_length, verbs_pd, ibv_mem, errno);
            return mkey_failure_status(m_adapter, m_flags, DPCP_ERR_UMEM);
        }
        m_ibv_mem = ibv_mem;
        m_idx = ((struct ibv_mr*)ibv_mem)->lkey;
        log_trace("direct_mkey::ibv_reg_mem: addr: %p len: %zd ibv_pd: %p ibv_mr: %p l_key: 0x%x\n",
                  m_address, m_length, verbs_pd, ibv_mem, m_idx);
        if (!m_idx) {
            return DPCP_ERR_NO_MEMORY;
        }
        return DPCP_OK;
    }

    return DPCP_ERR_UMEM;
}

// TODO: there is code duplication in create method, need to have one create function in
// mkey abstract class and have a virtual function to get params (see dek implementation).
status direct_mkey::create()
{
    if (m_ibv_mem) {
        return DPCP_OK;
    }
    status ro_status = mkey_validate_relaxed_ordering(m_adapter, m_flags);
    if (DPCP_OK != ro_status) {
        return ro_status;
    }
    uint32_t in[DEVX_ST_SZ_DW(create_mkey_in)] = {};
    uint32_t out[DEVX_ST_SZ_DW(create_mkey_out)] = {};
    size_t outlen = sizeof(out);
    uint32_t id = m_adapter->get_pd();
    if (0 == id) {
        log_error("direct_mkey::create PD num is not avalaible!\n");
        return DPCP_ERR_CREATE;
    }
    uint32_t umem_id = m_umem->get_id();
    log_trace("direct_mkey::create: addr: %p len: %zd pd: 0x%x mem_id: 0x%x\n", m_address, m_length,
              id, umem_id);
    // Set fields in mkey_entry
    void* p_mkeyc = DEVX_ADDR_OF(create_mkey_in, in, memory_key_mkey_entry);
    // 3 MSB of access mode (should be 0x1: MTT, so MSB are zeroed)
    DEVX_SET(mkc, p_mkeyc, access_mode_4_2, 0);
    // Allow local write access
    DEVX_SET(mkc, p_mkeyc, lw, 0x1);
    // Allow local read access
    DEVX_SET(mkc, p_mkeyc, lr, 0x1);
    // 2 LSB of the access mode, shall be set to 0x1 (MTT)
    DEVX_SET(mkc, p_mkeyc, access_mode_1_0, 0x1);
    // Relaxed ordering for write and read accesses per request flags
    DEVX_SET(mkc, p_mkeyc, relaxed_ordering_write, !!(m_flags & MKEY_RELAXED_ORDERING_WRITE));
    DEVX_SET(mkc, p_mkeyc, relaxed_ordering_read, !!(m_flags & MKEY_RELAXED_ORDERING_READ));
    // QPN this mkey is attached to.
    // When no QPN is attached must be set to 0xffffff.
    DEVX_SET(mkc, p_mkeyc, qpn, 0xffffff);
    // Obtain next Mkey counter from static value
    int mkey_cnt = g_mkey_cnt.load();
    while (!g_mkey_cnt.compare_exchange_strong(mkey_cnt, mkey_cnt + 1, std::memory_order_seq_cst) &&
           (mkey_cnt < g_mkey_cnt))
        ;
    // mkey_cnt now include incremented unique value
    //
    // SW managed ID that comes to reduce a chance were a wrong key is used due to
    // mkey
    // index reuse (SW reuses mkey)
    DEVX_SET(mkc, p_mkeyc, mkey_7_0, mkey_cnt % 0xFF);
    log_trace("create mkey_cnt %u\n", mkey_cnt);
    // Protection Domain
    DEVX_SET(mkc, p_mkeyc, pd, id);
    // Memory region address
    uint64_t addr = (uint64_t)m_address;
    if (m_flags & MKEY_ZERO_BASED) {
        // For Zero based addresses we need provide offset from page start
        addr = (uint64_t)m_address % get_page_size();
    }
    DEVX_SET64(mkc, p_mkeyc, start_addr, addr);
    // Memory region length
    DEVX_SET64(mkc, p_mkeyc, len, (uint64_t)m_length);
    // umem_id
    DEVX_SET(create_mkey_in, in, mkey_umem_valid, 1);
    DEVX_SET(create_mkey_in, in, mkey_umem_id, umem_id);

    DEVX_SET(create_mkey_in, in, opcode, MLX5_CMD_OP_CREATE_MKEY);
    status ret = obj::create(in, sizeof(in), out, outlen);
    if (DPCP_OK != ret) {
        return mkey_failure_status(m_adapter, m_flags, ret);
    }
    // 3 Bytes of the mkey index. Mkey index equals to 24 MSBs of the 32 bits
    // mkey.
    // The rest 8 LSB of the mkey are the variant part of the mkey, which is
    // selected
    // by the SW and set via Mkey Context.mkey_7_0
    //
    m_idx = DEVX_GET(create_mkey_out, out, mkey_index) << 8;
    m_idx |= (mkey_cnt % 0xFF);
    log_trace("mkey_cnt: %d mkey_idx: 0x%x\n", mkey_cnt, m_idx);
    return ret;
}

indirect_mkey::indirect_mkey(adapter* ad)
    : mkey(ad->get_ctx())
{
}

pattern_mkey::pattern_mkey(adapter* ad, void* address, mkey_flags flags, size_t stride_num,
                           size_t bbs_num, pattern_mkey_bb* bbs)
    : indirect_mkey(ad)
    , m_adapter(ad)
    , m_bbs_arr(bbs)
    , m_mkeys_arr(nullptr)
    , m_address(address)
    , m_stride_sz(0)
    , m_stride_num(stride_num)
    , m_bbs_num(bbs_num)
    , m_flags(flags)
    , m_idx(0)
{
    log_trace("stride_num %zd bbs_num %zd\n", stride_num, bbs_num);
    for (size_t i = 0; i < m_bbs_num; i++) {
        m_stride_sz += m_bbs_arr[i].m_length;
    }
    m_mkeys_arr = new (std::nothrow) mkey*[m_bbs_num];
    if (m_mkeys_arr) {
        for (size_t i = 0; i < m_bbs_num; i++) {
            m_mkeys_arr[i] = m_bbs_arr[i].m_key;
        }
    } else {
        log_warn("memory allocation failed for m_keys_arr!\n");
    }
}

pattern_mkey::~pattern_mkey()
{
    delete[] m_mkeys_arr;
}

status pattern_mkey::get_mkeys_num(size_t& mkeys_num)
{
    mkeys_num = m_bbs_num;
    return DPCP_OK;
}

status pattern_mkey::get_mkeys_lst(mkey*& mkeys_lst)
{
    if (m_mkeys_arr) {
        mkeys_lst = (mkey*)m_mkeys_arr;
        return DPCP_OK;
    }
    return DPCP_ERR_NO_MEMORY;
}

status pattern_mkey::get_stride_sz(size_t& stride_sz)
{
    stride_sz = m_stride_sz;
    return DPCP_OK;
}

status pattern_mkey::get_stride_num(size_t& stride_num)
{
    stride_num = m_stride_num;
    return DPCP_OK;
}

status pattern_mkey::get_id(uint32_t& id)
{
    id = m_idx;
    return DPCP_OK;
}

status pattern_mkey::get_address(void*& address)
{
    address = m_address;
    if (nullptr == address) {
        return DPCP_ERR_NO_MEMORY;
    }
    return DPCP_OK;
}

status pattern_mkey::get_length(size_t& len_)
{
    size_t len = m_stride_sz * m_stride_num;
    if (0 == len) {
        return DPCP_ERR_OUT_OF_RANGE;
    }
    len_ = len;
    return DPCP_OK;
}

status pattern_mkey::get_flags(mkey_flags& flags)
{
    flags = m_flags;
    return DPCP_OK;
}

/*
 * See PRM sec. 9.6.1, 18.3.1.1 and 30.6.1
 */
status pattern_mkey::create()
{
    status ret = mkey_validate_relaxed_ordering(m_adapter, m_flags);
    if (DPCP_OK != ret) {
        return ret;
    }
    // Max size of the Repeated Block header and entries.
    // Must be aligned to 4 octwords (octword in this case is 16Bytess).
    // If needed the last entries are padded with zeros.
    uint32_t aligned_sz = align<4u>((uint32_t)(m_bbs_num + 1));
    uint32_t repeat_block_sz =
        sizeof(mlx5_wqe_umr_repeat_block_seg) + aligned_sz * sizeof(mlx5_wqe_umr_repeat_ent_seg);
    size_t inlen = DEVX_ST_SZ_DW(create_mkey_in) + repeat_block_sz / sizeof(uint32_t);
    uint32_t* in = new (std::nothrow) uint32_t[inlen];
    if (nullptr == in) {
        return DPCP_ERR_NO_MEMORY;
    }
    inlen *= sizeof(uint32_t);
    memset(in, 0, inlen);
    uint32_t out[DEVX_ST_SZ_DW(create_mkey_out)] = {};
    size_t outlen = sizeof(out);
    log_trace("create this: %p inlen:%zd outl %zd\n", this, inlen, outlen);
    log_trace("create: %p repeat_block_sz: %d aligned_sz:%d addr: %p\n", this, repeat_block_sz,
              aligned_sz, m_address);
    DEVX_SET(create_mkey_in, in, translations_octword_actual_size, aligned_sz);
    // Set fields in mkey_entry context
    //
    void* p_mkeyc = DEVX_ADDR_OF(create_mkey_in, in, memory_key_mkey_entry);
    // 3 MSB of access mode (should be 0x1: MTT, so MSB are zeroed)
    DEVX_SET(mkc, p_mkeyc, access_mode_4_2, 0x0);
    // Allow local write access
    DEVX_SET(mkc, p_mkeyc, lw, 0x1);
    // Allow local read access
    DEVX_SET(mkc, p_mkeyc, lr, 0x1);
    // 2 LSB of the access mode, shall be set to 0x2 (KLM - indirect access)
    DEVX_SET(mkc, p_mkeyc, access_mode_1_0, 0x2);
    // Relaxed ordering for write and read accesses per request flags
    DEVX_SET(mkc, p_mkeyc, relaxed_ordering_write, !!(m_flags & MKEY_RELAXED_ORDERING_WRITE));
    DEVX_SET(mkc, p_mkeyc, relaxed_ordering_read, !!(m_flags & MKEY_RELAXED_ORDERING_READ));
    // QPN this mkey is attached to.
    // When no QPN is attached must be set to 0xffffff.
    DEVX_SET(mkc, p_mkeyc, qpn, 0xffffff);
    // Obtain next Mkey counter from static value
    int mkey_cnt = g_mkey_cnt.load();
    while (!g_mkey_cnt.compare_exchange_strong(mkey_cnt, mkey_cnt + 1, std::memory_order_seq_cst) &&
           (mkey_cnt < g_mkey_cnt))
        ;
    // mkey_cnt now include incremented unique value
    //
    // SW managed ID that comes to reduce a chance were a wrong key is used due to
    // mkey index reuse (SW reuses mkey)
    DEVX_SET(mkc, p_mkeyc, mkey_7_0, mkey_cnt % 0xFF);
    log_trace("create mkey_cnt %u\n", mkey_cnt);
    // Protection Domain
    uint32_t id = m_adapter->get_pd();
    if (0 == id) {
        log_error("direct_mkey::create PD num is not avalaible!\n");
        delete[] in;
        return DPCP_ERR_CREATE;
    }
    DEVX_SET(mkc, p_mkeyc, pd, id);
    // Memory region address
    uint64_t addr = (uint64_t)m_address % get_page_size();
    if (0 == (m_flags & MKEY_ZERO_BASED)) {
        addr = (uint64_t)m_address;
    }
    DEVX_SET64(mkc, p_mkeyc, start_addr, addr);
    // Memory region length
    addr = m_stride_sz * m_stride_num;
    DEVX_SET64(mkc, p_mkeyc, len, (uint64_t)addr);
    // size of the Repeated Block header and entries.
    // Must be aligned to 4 octwords (octword in this case is 16 Bytes).
    // If needed the last entries are padded with zeros.
    // aligned_sz = align(m_bbs_num+1, 4);
    DEVX_SET(mkc, p_mkeyc, translations_octword_size, aligned_sz);
    //
    // Fill repeated block format
    mlx5_wqe_umr_repeat_block_seg* p_repbls =
        (mlx5_wqe_umr_repeat_block_seg*)DEVX_ADDR_OF(create_mkey_in, in, klm_pas_mtt_bsf);
    // Memory Region stride size.
    // Memory region is divided into strides of a constant size.
    p_repbls->byte_count = htobe32((uint32_t)m_stride_sz);
    // 0x400 is reserved mkey that indicates to HW / FW that this is Repeated Block Format
    p_repbls->op = htobe32(0x400);
    // Number of strides in the memory region
    p_repbls->repeat_count = htobe32((uint32_t)m_stride_num);
    // Each stride of this memory region consists from “num_entries” number of building blocks
    // that can belong to a different mkey each.
    p_repbls->num_ent = htobe16((uint16_t)m_bbs_num);
    log_trace("bytecnt/cyc %zd repeatcnt %zd num_entries %zd\n", m_stride_sz, m_stride_num,
              m_bbs_num);
    //
    // Fill repeated block entries
    mlx5_wqe_umr_repeat_ent_seg* entries = (mlx5_wqe_umr_repeat_ent_seg*)&p_repbls->entries;
    for (uint32_t i = 0; i < m_bbs_num; i++) {

        entries[i].stride = htobe16((uint16_t)m_bbs_arr[i].m_stride_sz);

        entries[i].byte_count = htobe16((uint16_t)m_bbs_arr[i].m_length);

        ret = m_bbs_arr[i].m_key->get_id(id);
        if (DPCP_OK != ret) {
            log_trace("Can't get id for MKey %p ret = %d\n", m_bbs_arr[i].m_key, ret);
            delete[] in;
            return ret;
        }
        entries[i].memkey = htobe32(id);
        void* ad = nullptr;
        ret = m_bbs_arr[i].m_key->get_address(ad);
        if (DPCP_OK != ret) {
            log_trace("Can't get address for MKey %p ret = %d\n", m_bbs_arr[i].m_key, ret);
            delete[] in;
            return ret;
        }
        entries[i].va = htobe64((uint64_t)ad);
        log_trace("id 0x%x stride_sz %zd len %zd addr %p\n", id, m_bbs_arr[i].m_stride_sz,
                  m_bbs_arr[i].m_length, ad);
    }
    // send command
    DEVX_SET(create_mkey_in, in, opcode, MLX5_CMD_OP_CREATE_MKEY);
    ret = obj::create(in, inlen, out, outlen);
    if (DPCP_OK != ret) {
        delete[] in;
        return mkey_failure_status(m_adapter, m_flags, ret);
    }
    // 3 Bytes of the mkey index. Mkey index equals to 24 MSBs of the 32 bits
    // mkey.
    // The rest 8 LSB of the mkey are the variant part of the mkey, which is
    // selected
    // by the SW and set via Mkey Context.mkey_7_0
    //
    // Send command
    m_idx = DEVX_GET(create_mkey_out, out, mkey_index) << 8;
    m_idx |= (mkey_cnt % 0xFF);
    log_trace("mkey_cnt: %d mkey_idx: 0x%x\n", mkey_cnt, m_idx);
    delete[] in;
    return ret;
}

reserved_mkey::reserved_mkey(adapter* ad, reserved_mkey_type type, void* address, size_t length,
                             mkey_flags flags)
    : mkey(ad->get_ctx())
    , m_address(address)
    , m_length(length)
    , m_idx(0)
    , m_type(type)
    , m_flags(flags)
{
    log_trace("RMKEY CTR ad: %p type %u flags: %u\n", ad, (int)m_type, (int)m_flags);
}

reserved_mkey::~reserved_mkey()
{
}

status reserved_mkey::create()
{
    if (MKEY_RESERVED_DUMP_AND_FILL == m_type) {
        m_idx = 0x700;
        return DPCP_OK;
    }
    return DPCP_ERR_CREATE;
}

status reserved_mkey::get_address(void*& address)
{
    if (!m_idx) {
        return DPCP_ERR_CREATE;
    }
    address = m_address;
    return DPCP_OK;
}

status reserved_mkey::get_length(size_t& len)
{
    if (!m_idx) {
        return DPCP_ERR_CREATE;
    }
    len = m_length;
    if (0 == len) {
        return DPCP_ERR_OUT_OF_RANGE;
    }
    return DPCP_OK;
}

status reserved_mkey::get_type(reserved_mkey_type& type)
{
    type = m_type;
    return DPCP_OK;
}

status reserved_mkey::get_flags(mkey_flags& flags)
{
    if (!m_idx) {
        return DPCP_ERR_CREATE;
    }
    flags = m_flags;
    return DPCP_OK;
}

status reserved_mkey::get_id(uint32_t& id)
{
    if (!m_idx) {
        return DPCP_ERR_CREATE;
    }
    id = m_idx;
    return DPCP_OK;
}

base_ref_mkey::base_ref_mkey(adapter* ad, void* address, size_t length, uint32_t idx)
    : mkey(ad->get_ctx())
    , m_address(address)
    , m_length(length)
    , m_idx(idx)
    , m_flags(MKEY_NONE)
{
}

status base_ref_mkey::get_address(void*& address)
{
    if (!m_idx) {
        return DPCP_ERR_CREATE;
    }
    address = m_address;
    return DPCP_OK;
}

status base_ref_mkey::get_length(size_t& len)
{
    if (!m_idx) {
        return DPCP_ERR_CREATE;
    }
    len = m_length;
    if (0 == len) {
        return DPCP_ERR_OUT_OF_RANGE;
    }
    return DPCP_OK;
}

status base_ref_mkey::get_flags(mkey_flags& flags)
{
    if (!m_idx) {
        return DPCP_ERR_CREATE;
    }
    flags = m_flags;
    return DPCP_OK;
}

status base_ref_mkey::get_id(uint32_t& id)
{
    if (!m_idx) {
        return DPCP_ERR_CREATE;
    }
    id = m_idx;
    return DPCP_OK;
}

ref_mkey::ref_mkey(adapter* ad, void* address, size_t length)
    : base_ref_mkey(ad, address, length, 0)
{
    log_trace("REF KEY CTR ad: %p\n", ad);
}

status ref_mkey::create(mkey* parent)
{
    status ret = DPCP_OK;

    log_trace("ref_mkey::create: parent: 0x%p addr: %p len: %zd\n", parent, m_address, m_length);

    if (parent == nullptr || m_address == nullptr || m_length == 0) {
        return DPCP_ERR_INVALID_PARAM;
    }

    ret = parent->get_id(m_idx);
    if (DPCP_OK != ret) {
        log_trace("Can't get id for MKey %p ret = %d\n", parent, ret);
        return ret;
    }

    void* parent_addr = nullptr;
    ret = parent->get_address(parent_addr);
    if (DPCP_OK != ret) {
        log_trace("Can't get address for MKey %p ret = %d\n", parent, ret);
        return ret;
    }

    size_t parent_length = 0;
    ret = parent->get_length(parent_length);
    if (DPCP_OK != ret) {
        log_trace("Can't get address for MKey %p ret = %d\n", parent, ret);
        return ret;
    }

    ret = parent->get_flags(m_flags);
    if (DPCP_OK != ret) {
        log_trace("Can't get flags for MKey %p ret = %d\n", parent, ret);
        return ret;
    }

    if ((m_address < parent_addr) ||
        ((char*)m_address + m_length > (char*)parent_addr + parent_length)) {
        log_trace("Address %p (size %zd) is not a subregion of %p (addr %p size %zd)\n", m_address,
                  m_length, parent, parent_addr, parent_length);
        return DPCP_ERR_OUT_OF_RANGE;
    }

    return DPCP_OK;
}

extern_mkey::extern_mkey(adapter* ad, void* address, size_t length, uint32_t id)
    : base_ref_mkey(ad, address, length, id)
{
    log_trace("EXTERN KEY CTR ad: %p\n", ad);
}

crypto_mkey::crypto_mkey(adapter* ad, const uint32_t max_sge)
    : mkey(ad->get_ctx())
    , m_adapter(ad)
    , m_idx()
    , m_max_sge(max_sge)
{
}

status crypto_mkey::create()
{
    uint32_t in[DEVX_ST_SZ_DW(create_mkey_in)] = {};
    uint32_t out[DEVX_ST_SZ_DW(create_mkey_out)] = {};
    size_t outlen = sizeof(out);
    const uint32_t pd_id = m_adapter->get_pd();

    if (0 == pd_id) {
        log_error("crypto_mkey::create PD num is not avalaible!\n");
        return DPCP_ERR_INVALID_PARAM;
    }

    if (m_max_sge % 4 != 0) {
        log_error("crypto_mkey::create max_sge should be in multiplication of 4\n");
        return DPCP_ERR_INVALID_PARAM;
    }

    // Set fields in mkey_entry
    void* p_mkeyc = DEVX_ADDR_OF(create_mkey_in, in, memory_key_mkey_entry);

    // 2 LSB of the access mode, shall be set to 0x2 (KLM - indirect access)
    DEVX_SET(mkc, p_mkeyc, access_mode_1_0, MLX5_MKC_ACCESS_MODE_KLMS);
    DEVX_SET(mkc, p_mkeyc, log_entity_size, 0);

    DEVX_SET(mkc, p_mkeyc, free, 1);
    DEVX_SET(mkc, p_mkeyc, en_rinval, 1);
    // Allow local write access
    DEVX_SET(mkc, p_mkeyc, lw, 1);
    // Allow local read access
    DEVX_SET(mkc, p_mkeyc, lr, 1);
    // Not allow remote write access
    DEVX_SET(mkc, p_mkeyc, rw, 0);
    // Not allow remote read access
    DEVX_SET(mkc, p_mkeyc, rr, 0);
    // Enable umr operation on this MKey
    DEVX_SET(mkc, p_mkeyc, umr_en, 1);
    // When no QPN is attached must be set to 0xffffff.
    DEVX_SET(mkc, p_mkeyc, qpn, 0xffffff);
    // Set protection Domain
    DEVX_SET(mkc, p_mkeyc, pd, pd_id);
    DEVX_SET(mkc, p_mkeyc, translations_octword_size, 128);

    // TODO: need to understand if we can enable relax ordering as it improve performance.
    // DEVX_SET(mkc, p_mkeyc, relaxed_ordering_write, attr->relaxed_ordering_write);
    // DEVX_SET(mkc, p_mkeyc, relaxed_ordering_read, attr->relaxed_ordering_read);

    // Enable encryption and decryption operations
    DEVX_SET(mkc, p_mkeyc, crypto_en, 1);
    // Enable having bsf list on this MKey
    DEVX_SET(mkc, p_mkeyc, bsf_en, 1);
    // Size (in units of 16B) required for this MKey’s BSF. Must be a multiple of 4.
    DEVX_SET(mkc, p_mkeyc, bsf_octword_size, m_max_sge);

    // Obtain next Mkey counter from static value
    int mkey_cnt = g_mkey_cnt.load();
    while (!g_mkey_cnt.compare_exchange_strong(mkey_cnt, mkey_cnt + 1, std::memory_order_seq_cst) &&
           (mkey_cnt < g_mkey_cnt))
        ;
    // mkey_cnt now include incremented unique value
    //
    // SW managed ID that comes to reduce a chance were a wrong key is used due to
    // mkey
    // index reuse (SW reuses mkey)
    DEVX_SET(mkc, p_mkeyc, mkey_7_0, mkey_cnt % 0xFF);

    DEVX_SET(create_mkey_in, in, opcode, MLX5_CMD_OP_CREATE_MKEY);
    status ret = obj::create(in, sizeof(in), out, outlen);
    if (DPCP_OK != ret) {
        // The crypto_mkey API has no mkey_flags parameter, so the request has no write flag.
        return mkey_failure_status(m_adapter, MKEY_NONE, ret);
    }
    // 3 Bytes of the mkey index. Mkey index equals to 24 MSBs of the 32 bits
    // mkey.
    // The rest 8 LSB of the mkey are the variant part of the mkey, which is
    // selected
    // by the SW and set via Mkey Context.mkey_7_0
    //
    m_idx = DEVX_GET(create_mkey_out, out, mkey_index) << 8;
    m_idx |= (mkey_cnt % 0xFF);
    log_trace("mkey_cnt: %d mkey_idx: 0x%x\n", mkey_cnt, m_idx);
    return ret;
}

status crypto_mkey::get_id(uint32_t& id)
{
    id = m_idx;
    return DPCP_OK;
}

status crypto_mkey::get_address(void*& address)
{
    address = nullptr;
    return DPCP_OK;
}

status crypto_mkey::get_length(size_t& len_)
{
    len_ = 0;
    return DPCP_OK;
}

status crypto_mkey::get_flags(mkey_flags& flags)
{
    flags = MKEY_ZERO_BASED;
    return DPCP_OK;
}

} // namespace dpcp
