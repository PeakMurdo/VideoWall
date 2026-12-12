//  软解兜底：系统（Media Foundation）解不开的编码交给内置 ffmpeg 解
//  · 只在 MF 打不开文件 / 协商不出输出类型时才启用，能硬解的机器依旧走硬解
//  · 覆盖 HEVC(H.265)、AV1、VP9、H.264 的 8/10bit，8K 也能解
//  · 解码后立刻缩到目标尺寸（桌面就那么大，不做 8K 全尺寸中转，省内存）
#pragma once

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>
}

class SoftSource
{
public:
    ~SoftSource() { Close(); }

    bool Open(const std::wstring& path, UINT maxW, UINT maxH, bool gpuFrames)
    {
        Close();
        gpu_ = gpuFrames;

        char u8[MAX_PATH * 4] = {};
        WideCharToMultiByte(CP_UTF8, 0, path.c_str(), -1, u8, sizeof(u8), nullptr, nullptr);

        if (avformat_open_input(&fmt_, u8, nullptr, nullptr) < 0)
        {
            LogLine("soft container fail %ls", path.c_str());
            return false;
        }
        if (avformat_find_stream_info(fmt_, nullptr) < 0)
        {
            LogLine("soft streaminfo fail %ls", path.c_str());
            Close();
            return false;
        }

        int vs = av_find_best_stream(fmt_, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
        if (vs < 0) { Close(); return false; }
        vs_ = vs;
        st_ = fmt_->streams[vs_];

        const AVCodec* codec = avcodec_find_decoder(st_->codecpar->codec_id);
        if (!codec)
        {
            LogLine("soft no decoder codec_id=%d %ls", (int)st_->codecpar->codec_id, path.c_str());
            Close();
            return false;
        }

        dec_ = avcodec_alloc_context3(codec);
        if (!dec_) { Close(); return false; }
        avcodec_parameters_to_context(dec_, st_->codecpar);
        dec_->thread_count = 0;                       // 0 = 按核心数自动
        dec_->thread_type = FF_THREAD_SLICE | FF_THREAD_FRAME;
        if (avcodec_open2(dec_, codec, nullptr) < 0)
        {
            LogLine("soft decoder open fail %ls", path.c_str());
            Close();
            return false;
        }

        if (dec_->width <= 0 || dec_->height <= 0) { Close(); return false; }
        srcW_ = (UINT)dec_->width;
        srcH_ = (UINT)dec_->height;

        // 输出尺寸：不超过目标（屏幕），等比、偶数对齐
        UINT dw = srcW_, dh = srcH_;
        if (maxW && maxH)
        {
            double k = 1.0;
            if (srcW_ > maxW) k = (double)maxW / (double)srcW_;
            if ((double)srcH_ > 0 && (double)maxH / (double)srcH_ < k) k = (double)maxH / (double)srcH_;
            if (k < 1.0)
            {
                dw = (UINT)((double)srcW_ * k) & ~1u;
                dh = (UINT)((double)srcH_ * k) & ~1u;
                if (dw < 2) dw = 2;
                if (dh < 2) dh = 2;
            }
        }
        dstW_ = dw;
        dstH_ = dh;

        AVRational fr = st_->avg_frame_rate;
        if (fr.num <= 0 || fr.den <= 0) fr = st_->r_frame_rate;
        if (fr.num > 0 && fr.den > 0) fps_ = av_q2d(fr);
        if (fps_ < 1.0 || fps_ > 240.0) fps_ = 30.0;

        if (fmt_->duration > 0) duration_ = fmt_->duration / 1000;      // AV_TIME_BASE=1e6 -> ms
        for (unsigned i = 0; i < fmt_->nb_streams; ++i)
            if (fmt_->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) { hasAudio_ = true; break; }

        pkt_ = av_packet_alloc();
        frm_ = av_frame_alloc();
        if (!pkt_ || !frm_) { Close(); return false; }

        // 真解一帧出来：解码器注册成功不代表这个流能解，解不开要当场认栽
        bool eos = false;
        if (!DecodeOne(pend_, eos) || eos)
        {
            LogLine("soft first frame fail %ls", path.c_str());
            Close();
            return false;
        }
        hasPend_ = true;

        LogLine("soft open ok %ux%u -> %ux%u fps=%.2f dur=%lldms audio=%d %ls %ls",
                srcW_, srcH_, dstW_, dstH_, fps_, duration_, (int)hasAudio_,
                gpu_ ? L"nv12" : L"bgra", path.c_str());
        return true;
    }

    void Close()
    {
        if (sws_) { sws_freeContext(sws_); sws_ = nullptr; }
        if (pkt_) { av_packet_free(&pkt_); pkt_ = nullptr; }
        if (frm_) { av_frame_free(&frm_); frm_ = nullptr; }
        if (dec_) { avcodec_free_context(&dec_); dec_ = nullptr; }
        if (fmt_) { avformat_close_input(&fmt_); fmt_ = nullptr; }
        st_ = nullptr;
        vs_ = -1;
        swFmt_ = -1;
        swW_ = swH_ = 0;
        drained_ = false;
        hasPend_ = false;
        nv12buf_.clear();
    }

    bool Read(VideoFrame& out, bool& eos)
    {
        eos = false;
        if (!dec_) return false;
        if (hasPend_) { out = pend_; hasPend_ = false; return true; }
        return DecodeOne(out, eos);
    }

    void SeekTo(double sec)
    {
        if (!fmt_ || !dec_) return;
        int64_t ts = (int64_t)(sec / av_q2d(st_->time_base));
        if (av_seek_frame(fmt_, vs_, ts, AVSEEK_FLAG_BACKWARD) < 0 && ts != 0)
            av_seek_frame(fmt_, vs_, 0, AVSEEK_FLAG_BACKWARD);
        avcodec_flush_buffers(dec_);
        drained_ = false;
        hasPend_ = false;
    }

    bool Ok()      const { return dec_ != nullptr; }
    UINT SrcW()    const { return srcW_; }
    UINT SrcH()    const { return srcH_; }
    UINT OutW()    const { return dstW_; }
    UINT OutH()    const { return dstH_; }
    double Fps()   const { return fps_; }
    LONGLONG DurMs() const { return duration_; }
    bool HasAudio() const { return hasAudio_; }

private:
    bool DecodeOne(VideoFrame& out, bool& eos)
    {
        eos = false;
        for (int guard = 0; guard < 300; ++guard)
        {
            if (!dec_) return false;
            int r = avcodec_receive_frame(dec_, frm_);
            if (r == 0)
            {
                double pts = 0.0;
                if (frm_->best_effort_timestamp != AV_NOPTS_VALUE)
                    pts = (double)frm_->best_effort_timestamp * av_q2d(st_->time_base);
                out.pts = pts;
                bool ok = Convert(out, frm_);
                av_frame_unref(frm_);
                return ok;
            }
            if (r == AVERROR_EOF) { eos = true; return false; }
            if (r != AVERROR(EAGAIN)) { LogLine("soft receive fail %d", r); return false; }

            if (drained_) { eos = true; return false; }

            int rp = av_read_frame(fmt_, pkt_);
            if (rp == AVERROR_EOF)
            {
                avcodec_send_packet(dec_, nullptr);      // 排空
                drained_ = true;
                continue;
            }
            if (rp < 0) { LogLine("soft read fail %d", rp); return false; }
            if (pkt_->stream_index == vs_) avcodec_send_packet(dec_, pkt_);
            av_packet_unref(pkt_);
        }
        return false;
    }

    bool Convert(VideoFrame& out, AVFrame* f)
    {
        if (!sws_ || swFmt_ != f->format || swW_ != f->width || swH_ != f->height)
        {
            if (sws_) sws_freeContext(sws_);
            sws_ = sws_getContext(f->width, f->height, (AVPixelFormat)f->format,
                                  (int)dstW_, (int)dstH_,
                                  gpu_ ? AV_PIX_FMT_NV12 : AV_PIX_FMT_BGRA,
                                  SWS_BILINEAR, nullptr, nullptr, nullptr);
            swFmt_ = f->format;
            swW_ = f->width;
            swH_ = f->height;
            if (!sws_) { LogLine("soft sws fail fmt=%d", (int)f->format); return false; }
        }

        if (gpu_)
        {
            const size_t ysz = (size_t)dstW_ * dstH_;
            nv12buf_.resize(ysz * 3 / 2);
            uint8_t* d[2] = { nv12buf_.data(), nv12buf_.data() + ysz };
            int ds[2] = { (int)dstW_, (int)dstW_ };
            sws_scale(sws_, f->data, f->linesize, 0, f->height, d, ds);
            out.nv12 = true;
            out.nv = nv12buf_.data();
        }
        else
        {
            out.px.resize((size_t)dstW_ * 4 * dstH_);
            uint8_t* d[1] = { out.px.data() };
            int ds[1] = { (int)dstW_ * 4 };
            sws_scale(sws_, f->data, f->linesize, 0, f->height, d, ds);
            out.nv12 = false;
            out.nv = nullptr;
        }
        out.w = dstW_;
        out.h = dstH_;
        return true;
    }

    AVFormatContext* fmt_ = nullptr;
    AVCodecContext*  dec_ = nullptr;
    AVStream*        st_ = nullptr;
    SwsContext*      sws_ = nullptr;
    AVPacket*        pkt_ = nullptr;
    AVFrame*         frm_ = nullptr;
    VideoFrame       pend_;
    std::vector<BYTE> nv12buf_;
    int  vs_ = -1;
    int  swFmt_ = -1, swW_ = 0, swH_ = 0;
    bool gpu_ = true;
    bool drained_ = false;
    bool hasPend_ = false;
    UINT srcW_ = 0, srcH_ = 0, dstW_ = 0, dstH_ = 0;
    double fps_ = 30.0;
    LONGLONG duration_ = 0;
    bool hasAudio_ = false;
};
