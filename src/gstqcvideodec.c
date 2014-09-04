/*
 * GStreamer
 * Copyright (C) 2005 Thomas Vander Stichele <thomas@apestaart.org>
 * Copyright (C) 2005 Ronald S. Bultje <rbultje@ronald.bitfreak.net>
 * Copyright (C) 2014 c_kamuju <<user@hostname.org>>
 * 
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 *
 * Alternatively, the contents of this file may be used under the
 * GNU Lesser General Public License Version 2.1 (the "LGPL"), in
 * which case the following provisions apply instead of the ones
 * mentioned above:
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

/**
 * SECTION:element-qcvideodec
 *
 * FIXME:Describe qcvideodec here.
 *
 * <refsect2>
 * <title>Example launch line</title>
 * |[
 * gst-launch -v -m fakesrc ! qcvideodec ! fakesink silent=TRUE
 * ]|
 * </refsect2>
 */

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gst/gst.h>

#include "gstqcvideodec.h"

GST_DEBUG_CATEGORY_STATIC (gst_qcvideodec_debug);
#define GST_CAT_DEFAULT gst_qcvideodec_debug

/* Filter signals and args */
enum
{
  /* FILL ME */
  LAST_SIGNAL
};

enum
{
  PROP_0,
  PROP_SILENT
};

/* the capabilities of the inputs and outputs.
 *
 * describe the real formats here.
 */
static GstStaticPadTemplate sink_factory = GST_STATIC_PAD_TEMPLATE ("sink",
    GST_PAD_SINK,
    GST_PAD_ALWAYS,
    GST_STATIC_CAPS ("ANY")
    );

static GstStaticPadTemplate src_factory = GST_STATIC_PAD_TEMPLATE ("src",
    GST_PAD_SRC,
    GST_PAD_ALWAYS,
    GST_STATIC_CAPS ("ANY")
    );

#define gst_qcvideodec_parent_class parent_class
G_DEFINE_TYPE (Gstqcvideodec, gst_qcvideodec, GST_TYPE_VIDEO_DECODER);

static void gst_qcvideodec_set_property (GObject * object, guint prop_id,
    const GValue * value, GParamSpec * pspec);
static void gst_qcvideodec_get_property (GObject * object, guint prop_id,
    GValue * value, GParamSpec * pspec);

static gboolean gst_qcvideodec_sink_event (GstPad * pad, GstObject * parent, GstEvent * event);
static GstFlowReturn gst_qcvideodec_chain (GstPad * pad, GstObject * parent, GstBuffer * buf);

static gboolean gst_qcvideodec_open (GstVideoDecoder * decoder);
static gboolean gst_qcvideodec_start (GstVideoDecoder * decoder);
static gboolean gst_qcvideodec_stop (GstVideoDecoder * decoder);
static gboolean gst_qcvideodec_set_format (GstVideoDecoder * decoder,GstVideoCodecState * state);
static gboolean gst_qcvideodec_close (GstVideoDecoder * decoder);
static GstFlowReturn gst_qcvideodec_handle_frame (GstVideoDecoder * decoder,GstVideoCodecFrame * frame);
static GstFlowReturn gst_qcvideodec_finish (GstVideoDecoder * decoder);
static gboolean gst_qcvideodec_decide_allocation (GstVideoDecoder * decoder, GstQuery * query);

static void* video_thread (Gstqcvideodec *);
static void* async_thread (Gstqcvideodec *);
static gboolean gst_qcvideodec_set_buffers (GstVideoDecoder * decoder);
static GstFlowReturn gst_qcvideodec_decode_buffer(Gstqcvideodec *decode_context, GstBuffer * buf,GstVideoCodecFrame * frame);
static GstStateChangeReturn gst_qcvideodec_change_state (GstElement * element,GstStateChange transition);

static pthread_mutex_t read_lock;
static int total_frames = 0;
static int First_frame = 1;
int reconfig =0;
static struct vdec_bufferpayload *temp_input_buffer = NULL;
static int cnt = 0;

FILE * outputBufferFile;
GstVideoCodecFrame *g_frame,*g_frame1, *g_frame2,*g_frame3,*g_frame4;
static GstFlowReturn gst_qcvideodec_finish (GstVideoDecoder * decoder)
{

 g_print("\n\ngst_qcvideodec_finish ***************-----------------****************\n\n");
 return GST_FLOW_OK;

}
#if 0
static GstStateChangeReturn gst_qcvideodec_change_state (GstElement * element,GstStateChange transition)
{
  Gstqcvideodec *self;
  GstStateChangeReturn ret = GST_STATE_CHANGE_SUCCESS;
  g_print("\ngst_qcvideodec_change_state Enter :: \n");
  g_return_val_if_fail (GST_IS_QCVIDEODEC(element),GST_STATE_CHANGE_FAILURE);
  self = GST_QCVIDEODEC(element);

  switch (transition) {
    case GST_STATE_CHANGE_NULL_TO_READY:
//      if (!gst_omx_video_dec_open (self))
//        ret = GST_STATE_CHANGE_FAILURE;
      gst_qcvideodec_open(self);
      g_print("\n prasanth GST_STATE_CHANGE_NULL_TO_READY  \n");
      break;
    case GST_STATE_CHANGE_READY_TO_PAUSED:
/*      if (self->in_port)
        gst_omx_port_set_flushing (self->in_port, FALSE);
      if (self->out_port)
        gst_omx_port_set_flushing (self->out_port, FALSE);
      self->downstream_flow_ret = GST_FLOW_OK;
      self->draining = FALSE;
      self->started = FALSE;*/
      gst_qcvideodec_set_format(self,NULL);
      g_print("\n prasanth GST_STATE_CHANGE_READY_TO_PAUSED  \n");
      break;
    case GST_STATE_CHANGE_PAUSED_TO_PLAYING:
       g_print("\n prasanth GST_STATE_CHANGE_PAUSED_TO_PLAYING \n");
      break;
    case GST_STATE_CHANGE_PAUSED_TO_READY:
 /*     if (self->in_port)
        gst_omx_port_set_flushing (self->in_port, TRUE);
      if (self->out_port)
        gst_omx_port_set_flushing (self->out_port, TRUE);

      g_mutex_lock (self->drain_lock);
      self->draining = FALSE;
      g_cond_broadcast (self->drain_cond);
      g_mutex_unlock (self->drain_lock);*/
       g_print("\n prasanth GST_STATE_CHANGE_PAUSED_TO_READY \n");
      break;
    default:
      break;
  }
/*
  if (ret == GST_STATE_CHANGE_FAILURE)
    return ret;

  ret =
      GST_ELEMENT_CLASS (gst_omx_video_dec_parent_class)->change_state (element,
      transition);

  if (ret == GST_STATE_CHANGE_FAILURE)
    return ret;

  switch (transition) {
    case GST_STATE_CHANGE_PLAYING_TO_PAUSED:
      break;
    case GST_STATE_CHANGE_PAUSED_TO_READY:
      self->downstream_flow_ret = GST_FLOW_FLUSHING;
      self->started = FALSE;

      if (!gst_omx_video_dec_shutdown (self))
        ret = GST_STATE_CHANGE_FAILURE;
      break;
    case GST_STATE_CHANGE_READY_TO_NULL:
      if (!gst_omx_video_dec_close (self))
        ret = GST_STATE_CHANGE_FAILURE;
      break;
    default:
      break;
  }
*/
  return ret;

}
#endif
static gboolean gst_qcvideodec_open (GstVideoDecoder * decoder)
{
  pthread_mutexattr_t init_values;
  struct video_queue_context *queue_ptr = NULL;
  Gstqcvideodec *dec = GST_QCVIDEODEC (decoder);
   g_print("\n gst_qcvideodec_open Enter: ### \n");
  /* Open ion drive for memory allocations */
  dec->m_vdec_ion_devicefd = open ("/dev/ion", O_RDONLY);

  if (dec->m_vdec_ion_devicefd < 0) {
    g_print("\nERROR: ION Device open() Failed -------- \n");
  }

  dec->video_driver_fd = open ("/dev/msm_vidc_dec", \
                     O_RDWR | O_NONBLOCK);

  if (dec->video_driver_fd < 0)
  {
    g_print("\n ERROR : /dev/msm_vidc_dev Open failed ------\n");
  }

  outputBufferFile = fopen ("output11.yuv","wb");

  /*Create Queue related data structures*/
  queue_ptr = &dec->queue_context;
  queue_ptr->commandq_size = 50;
  queue_ptr->dataq_size = 50;

  sem_init(&queue_ptr->sem_message,0, 0);
  sem_init(&dec->sem_synchronize,0, 0);
  sem_init(&dec->sem_input_buf_done,0, 0);
  sem_init(&dec->sem_output_buf_done,0, 0);

  pthread_mutexattr_init (&init_values);
  pthread_mutex_init (&queue_ptr->mutex,&init_values);
  pthread_mutex_init (&read_lock,&init_values);
  g_print("\n create Queues");
  queue_ptr->ptr_cmdq = (struct video_msgq*) \
                        calloc (sizeof (struct video_msgq),
                  queue_ptr->commandq_size);
  queue_ptr->ptr_dataq = (struct video_msgq*) \
              calloc (sizeof (struct video_msgq),
                  queue_ptr->dataq_size
                  );

  if ( queue_ptr->ptr_cmdq == NULL ||
     queue_ptr->ptr_dataq == NULL)
  {
     g_print("\n ERROR : Not able to create Queue ------\n");
  }
  g_print("\n create Threads");
  /*Create two threads*/
  if ( (pthread_create (&dec->videothread_id,NULL,video_thread,dec) < 0) ||
         (pthread_create (&dec->asyncthread_id,NULL,async_thread,dec) < 0))
  {
    g_print("\n ERROR : Not able to create threads ------\n");
  }
   g_print("\n Init success ------\n");

 return TRUE;
}
static gboolean gst_qcvideodec_start (GstVideoDecoder * decoder)
{
   g_print("\n gst_qcvideodec_start ### \n");
  return TRUE;
}
static gboolean gst_qcvideodec_stop (GstVideoDecoder * decoder)
{
  Gstqcvideodec *dec = GST_QCVIDEODEC (decoder);
  g_print("\n gst_qcvideodec_stop ### \n");

  if (dec->input_state) {
    gst_video_codec_state_unref (dec->input_state);
    dec->input_state = NULL;
  }
  if (dec->output_state) {
    gst_video_codec_state_unref (dec->output_state);
    dec->output_state = NULL;
  }
  return TRUE;
}
static gboolean gst_qcvideodec_set_format (GstVideoDecoder * decoder,GstVideoCodecState * state)
{
  struct vdec_ioctl_msg ioctl_msg = {NULL,NULL};
  struct video_queue_context *queue_ptr = NULL;
  enum vdec_output_fromat output_format  = VDEC_YUV_FORMAT_TILE_4x2;
  Gstqcvideodec *dec = GST_QCVIDEODEC (decoder);
  GstBuffer *buffer;
  GstMapInfo minfo;
  struct vdec_input_frameinfo frameinfo;
  GstVideoInfo *Vinfo;
  GstCaps *caps; 
  GstStructure *gststru;
  gchar *caps_data;
 // GstVideoCodecState *state;
  GstVideoFormat fmt = GST_VIDEO_FORMAT_NV12_64Z32;
  GstVideoInfo *info;

  g_print("\n gst_qcvideodec_set_format Enter: ### \n");
  info = &dec->input_state->info;
   /* Keep a copy of the input state */
  if (dec->input_state)
    gst_video_codec_state_unref(dec->input_state);
  dec->input_state = gst_video_codec_state_ref (state);

  caps = state->caps;
  buffer = state->codec_data;
  Vinfo  = &state->info;
  gst_buffer_map (buffer, &minfo, GST_MAP_READ);
  caps_data = gst_caps_to_string(caps);
  caps = gst_caps_make_writable (gst_pad_query_caps (dec->srcpad, NULL));
  GST_VIDEO_FORMAT_INFO_NAME(Vinfo->finfo);
  gst_pad_set_caps (dec->srcpad, caps);
  gst_caps_unref (caps);
  g_print("\n gst_qcvideodec_set_format Enter: caps_data : %s \n",caps_data);
  g_print("\n gst_qcvideodec_set_format Enter: data_size : %d \n",minfo.size);
  g_print("\n gst_qcvideodec_set_format Enter: format : %s \n",GST_VIDEO_FORMAT_INFO_NAME(Vinfo->finfo));
  g_print("\n gst_qcvideodec_set_format Enter: width : %d , Height : %d \n",Vinfo->width,Vinfo->height);
  /*To-Do : as of now values are had coded..we need to get it from upper layer */
 // dec->decoder_format = VDEC_CODECTYPE_H264;
  dec->decoder_format = VDEC_CODECTYPE_MPEG4;

    /*Initialize Decoder with codec type and resolution*/
  ioctl_msg.in = &dec->decoder_format;
  ioctl_msg.out = NULL;

  if (ioctl (dec->video_driver_fd,VDEC_IOCTL_SET_CODEC,
         (void*)&ioctl_msg) < 0)
  {
    g_print("\n Set codec type failed");
    return -1;
  }
  g_print("\n************ MPEG4 codec was seT***************************\n");
  /*Set the output format*/
  ioctl_msg.in = &output_format;
  ioctl_msg.out = NULL;

  if (ioctl (dec->video_driver_fd,VDEC_IOCTL_SET_OUTPUT_FORMAT,
         (void*)&ioctl_msg) < 0)
  {
    g_print("\n Set output format failed");
    return -1;
  }
 
  /*To-Do */
  dec->video_resoultion.frame_width = Vinfo->width;
  dec->video_resoultion.frame_height = Vinfo->height;

  ioctl_msg.in = &dec->video_resoultion;
  ioctl_msg.out = NULL;

  if (ioctl (dec->video_driver_fd,VDEC_IOCTL_SET_PICRES,
         (void*)&ioctl_msg) < 0)
  {
    g_print("\n Set Resolution failed");
    return -1;
  }
  g_print("\n After Set Resolution");

  g_print("\n Query Input bufffer requirements");
  /*Get the Buffer requirements for input and output ports*/
  dec->input_buffer.buffer_type = VDEC_BUFFER_TYPE_INPUT;
  ioctl_msg.in = NULL;
  ioctl_msg.out = &dec->input_buffer;

  if (ioctl (dec->video_driver_fd,VDEC_IOCTL_GET_BUFFER_REQ,
         (void*)&ioctl_msg) < 0)
  {
    g_print("\n Requesting for input buffer requirements failed");
    return -1;
  }

  g_print("\n input Size=%d min count =%d actual count = %d, maxcount = %d,alignment = %d,buf_poolid= %d,meta_buffer_size=%d",\
              dec->input_buffer.buffer_size,\
              dec->input_buffer.mincount,\
              dec->input_buffer.actualcount,\
              dec->input_buffer.maxcount,\
              dec->input_buffer.alignment,\
              dec->input_buffer.buf_poolid,\
              dec->input_buffer.meta_buffer_size);


  dec->input_buffer.buffer_type = VDEC_BUFFER_TYPE_INPUT;
  ioctl_msg.in = &dec->input_buffer;
  ioctl_msg.out = NULL;
  dec->input_buffer.actualcount = dec->input_buffer.mincount + 2;

  if (ioctl (dec->video_driver_fd,VDEC_IOCTL_SET_BUFFER_REQ,
         (void*)&ioctl_msg) < 0)
  {
    g_print("\n Set Buffer Requirements Failed");
    return -1;
  }


  g_print("\n Query output bufffer requirements");
  dec->output_buffer.buffer_type = VDEC_BUFFER_TYPE_OUTPUT;
  ioctl_msg.in = NULL;
  ioctl_msg.out = &dec->output_buffer;

  if (ioctl (dec->video_driver_fd,VDEC_IOCTL_GET_BUFFER_REQ,
         (void*)&ioctl_msg) < 0)
  {
    g_print("\n Requesting for output buffer requirements failed");
    return -1;
  }

  g_print("\n output_buffer Size=%d min count =%d actual count = %d, maxcount = %d,alignment = %d,buf_poolid= %d,meta_buffer_size=%d",\
              dec->output_buffer.buffer_size,\
              dec->output_buffer.mincount,\
              dec->output_buffer.actualcount,\
              dec->output_buffer.maxcount,\
              dec->output_buffer.alignment,\
              dec->output_buffer.buf_poolid,\
              dec->output_buffer.meta_buffer_size);


   /*Allocate input and output buffers*/
  if ((ion_allocate_buffer(VDEC_BUFFER_TYPE_INPUT,
                      dec)== -1))
  {
    g_print("\n Error in input Buffer allocation");
  }
  if ((ion_allocate_buffer(VDEC_BUFFER_TYPE_OUTPUT,
                      dec)== -1))
  {
    g_print("\n Error in output Buffer allocation");
  }
  g_print("\n Going to set output_state ----------------------\n");
  g_print("\n Going to set output_state :%d , %d , %d \n", fmt,Vinfo->width,Vinfo->height);
  /* Create the output state */
 //  memcpy(&dec->output_state->info,&Vinfo,sizeof(GstVideoInfo));
  dec->output_state = gst_video_decoder_set_output_state (decoder, fmt,Vinfo->width,Vinfo->height,dec->input_state);
  //dec->output_state = gst_video_decoder_set_output_state (GST_VIDEO_DECODER (dec), fmt,info->width,info->height,dec->input_state);
  gst_video_decoder_negotiate (GST_VIDEO_DECODER (dec));

  gst_qcvideodec_set_buffers (dec);
/* send the header info */
    memcpy(dec->ptr_inputbuffer [total_frames].bufferaddr,minfo.data,minfo.size); 
    g_print("\n Read  Frame from File szie = %u",minfo.size);
    frameinfo.bufferaddr = dec->ptr_inputbuffer [total_frames].bufferaddr;
    frameinfo.offset = 0;
    frameinfo.pmem_fd = dec->ptr_inputbuffer [total_frames].pmem_fd;
    frameinfo.pmem_offset = dec->ptr_inputbuffer [total_frames].offset;
    frameinfo.datalen = minfo.size;
    frameinfo.client_data = (struct vdec_bufferpayload *)&dec->ptr_inputbuffer [total_frames];
    /*TODO: Time stamp needs to be updated*/
    ioctl_msg.in = &frameinfo;
    ioctl_msg.out = NULL;
    g_print ("\n input frame Client Data  address = %p and buff add : %p",frameinfo.client_data,frameinfo.bufferaddr);
    if (ioctl (dec->video_driver_fd,VDEC_IOCTL_DECODE_FRAME,
         &ioctl_msg) < 0)
    {
      g_print("\n Decoder frame failed");
      return -1;
    }
 //   total_frames++;
  sem_wait(&dec->sem_input_buf_done);
  return TRUE;
}

static gboolean gst_qcvideodec_set_buffers (GstVideoDecoder * decoder)
{
  struct vdec_ioctl_msg ioctl_msg = {NULL,NULL};
  struct vdec_input_frameinfo frameinfo;
  struct vdec_fillbuffer_cmd fillbuffer;
  unsigned int i = 0;
  unsigned int data_len =0;
  Gstqcvideodec *dec = GST_QCVIDEODEC (decoder);

  memset ((unsigned char*)&frameinfo,0,sizeof (struct vdec_input_frameinfo));
  memset ((unsigned char*)&fillbuffer,0,sizeof (struct vdec_fillbuffer_cmd));

  if (dec == NULL)
  {
    return -1;
  }

  if (ioctl (dec->video_driver_fd,VDEC_IOCTL_CMD_START,NULL) < 0)
  {
    g_print("\n Start failed");
    return -1;
  }

  g_print("\n Start Issued successfully waiting for Start Done");
  /*Wait for Start command response*/
    sem_wait (&dec->sem_synchronize);

  /*Push output Buffers*/
  i = 0;
  while (i < dec->output_buffer.mincount)
  {
    fillbuffer.buffer.buffer_len =
                               dec->ptr_outputbuffer [i].buffer_len;
    fillbuffer.buffer.bufferaddr =
                               dec->ptr_outputbuffer [i].bufferaddr;
    fillbuffer.buffer.offset =
                               dec->ptr_outputbuffer [i].offset;
    fillbuffer.buffer.pmem_fd =
                               dec->ptr_outputbuffer [i].pmem_fd;
    fillbuffer.client_data = (void *)&dec->ptr_respbuffer[i];
    g_print ("\n Client Data on output = %p and bufferaddr = %p",fillbuffer.client_data,dec->ptr_outputbuffer [i].bufferaddr);
    ioctl_msg.in = &fillbuffer;
    ioctl_msg.out = NULL;

    if (ioctl (dec->video_driver_fd,
           VDEC_IOCTL_FILL_OUTPUT_BUFFER,&ioctl_msg) < 0)
    {
      g_print("\n Decoder frame failed");
      return -1;
    }
    i++;
  }
   g_print("\n output buffers set properly");
  return TRUE;
}
static gboolean gst_qcvideodec_close (GstVideoDecoder *decoder)
{
  Gstqcvideodec *dec = GST_QCVIDEODEC (decoder);
    if (dec == NULL)
  {
    return -1;
  }

  if (dec->queue_context.ptr_cmdq)
  {
    free (dec->queue_context.ptr_cmdq);
    dec->queue_context.ptr_cmdq = NULL;
  }
  if (dec->queue_context.ptr_dataq)
  {
    free (dec->queue_context.ptr_dataq);
    dec->queue_context.ptr_dataq = NULL;
  }
  sem_destroy (&dec->queue_context.sem_message);
  sem_destroy (&dec->sem_input_buf_done);
  sem_destroy (&dec->sem_output_buf_done);
  sem_destroy (&dec->sem_synchronize);

  pthread_mutex_destroy(&dec->queue_context.mutex);
  pthread_mutex_destroy (&read_lock);
  g_print("\n all threads are closed\n");
  return TRUE;
}


static GstFlowReturn gst_qcvideodec_handle_frame (GstVideoDecoder *decoder_cxt,GstVideoCodecFrame * frame)
{
  GstFlowReturn res;
  Gstqcvideodec *dec = GST_QCVIDEODEC (decoder_cxt);
  GST_VIDEO_DECODER_STREAM_LOCK (decoder_cxt);
  g_print("\n main_thread gst_qcvideodec_handle_frame Enter: ### \n");
  GST_VIDEO_DECODER_STREAM_UNLOCK (decoder_cxt);
       //     g_print("\n11 >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
       //   g_print("\n main_thread system_frame_number : %d , %d, %d, %d \n",frame->system_frame_number,frame->decode_frame_number,frame->presentation_frame_number,frame->distance_from_sync);
       //   g_print("\n main_thread time : %lld , %lld , %lld \n",frame->dts,frame->pts,frame->duration);
       //   g_print("\n main_thread address : %p , %p \n",frame->input_buffer,frame->output_buffer);
       //   g_print("\n11 >>>>>>>>>>>>>>>>>>>>>>>>>>>>> end\n");

  res = gst_qcvideodec_decode_buffer (dec, frame->input_buffer, frame);
  g_print("\n11 returning >>>>>>>>>>>>>>>>>>>>>>>>>>>>> done\n");
  GST_VIDEO_DECODER_STREAM_UNLOCK (decoder_cxt);
 
/*   if(frame->system_frame_number >= 3)
      sem_wait(&dec->sem_output_buf_done);

  
 // g_print("\n decode_frame_number : %d\n",g_frame1->decode_frame_number);
 // g_print("\n presentation_frame_number : %d\n",g_frame1->presentation_frame_number);
 // g_print("\n distance_from_sync : %d\n",g_frame1->distance_from_sync);
/*  switch (res) {
    case GST_FLOW_OK:
      res = gst_video_decoder_finish_frame (decoder_cxt, frame);
      break;
    case GST_CUSTOM_FLOW_DROP:
      res = gst_video_decoder_drop_frame (decoder_cxt, frame);
      break;
    default:
      gst_video_codec_frame_unref (frame);
      break;
  }*/
     sem_wait(&dec->sem_input_buf_done);
  return res;
}

static GstFlowReturn gst_qcvideodec_decode_buffer(Gstqcvideodec *dec, GstBuffer * buf,GstVideoCodecFrame * frame)
{
  Gstqcvideodec *decode_context;
  int size;
  int j=0;
  struct vdec_ioctl_msg ioctl_msg = {NULL,NULL};
  struct vdec_input_frameinfo frameinfo;
  struct vdec_fillbuffer_cmd fillbuffer;
  unsigned int data_len =0;
  GstMapInfo in_map_info = GST_MAP_INFO_INIT;
  GstFlowReturn result;

  decode_context = GST_QCVIDEODEC (dec);
  size = gst_buffer_get_size (buf);
  data_len = size;
   g_print ("\nprasanth buffer count : %d and size is : %d\n",cnt,size);
 // if (filter->silent == FALSE)
 //   g_print ("I'm plugged, therefore I'm in.\n");
  cnt++;


  gst_buffer_map(buf, &in_map_info, GST_MAP_READ);
 // memcpy(decode_context->ptr_inputbuffer [total_frames].bufferaddr,in_map_info.data,in_map_info.size);
#if 0
  /*push input buffers*/
  if (total_frames < 1)//decode_context->input_buffer.mincount)
  {
  //  ((char*)decode_context->ptr_inputbuffer [total_frames].bufferaddr)[0]=0;
  //  ((char*)decode_context->ptr_inputbuffer [total_frames].bufferaddr)[1]=0;
  //  ((char*)decode_context->ptr_inputbuffer [total_frames].bufferaddr)[2]=0;
  //  ((char*)decode_context->ptr_inputbuffer [total_frames].bufferaddr)[3]=1;
    memcpy(decode_context->ptr_inputbuffer [total_frames].bufferaddr,in_map_info.data,in_map_info.size); 
    g_print("\n Read  Frame from File szie = %u",size);
    frameinfo.bufferaddr = decode_context->ptr_inputbuffer [total_frames].bufferaddr;
    frameinfo.offset = 0;
    frameinfo.pmem_fd = decode_context->ptr_inputbuffer [total_frames].pmem_fd;
    frameinfo.pmem_offset = decode_context->ptr_inputbuffer [total_frames].offset;
    frameinfo.datalen = data_len;
    frameinfo.client_data = (struct vdec_bufferpayload *)&decode_context->ptr_inputbuffer [total_frames];
    /*TODO: Time stamp needs to be updated*/
    ioctl_msg.in = &frameinfo;
    ioctl_msg.out = NULL;
    g_print ("\n input frame Client Data  address = %p and buff add : %p",frameinfo.client_data,frameinfo.bufferaddr);
    if (ioctl (decode_context->video_driver_fd,VDEC_IOCTL_DECODE_FRAME,
         &ioctl_msg) < 0)
    {
      g_print("\n Decoder frame failed");
      return -1;
    }
  }
  else
#endif
  {
   //      ((char *)temp_input_buffer->bufferaddr)[0]=0;
   //      ((char *)temp_input_buffer->bufferaddr)[1]=0;
   //      ((char *)temp_input_buffer->bufferaddr)[2]=0;
   //      ((char *)temp_input_buffer->bufferaddr)[3]=1;
         memcpy(temp_input_buffer->bufferaddr,in_map_info.data,in_map_info.size); 
          frameinfo.bufferaddr = temp_input_buffer->bufferaddr;
          frameinfo.offset = 0;
          frameinfo.pmem_fd = temp_input_buffer->pmem_fd;
          frameinfo.pmem_offset = temp_input_buffer->offset;
          frameinfo.datalen = data_len;
          frameinfo.client_data = (struct vdec_bufferpayload *)\
                       temp_input_buffer;

          ioctl_msg.in = &frameinfo;
          ioctl_msg.out = NULL;
          if (ioctl(decode_context->video_driver_fd,VDEC_IOCTL_DECODE_FRAME,
               &ioctl_msg) < 0)
          {
            g_print("\n Decoder frame failed");
            sem_post (&decode_context->sem_synchronize);
          }

  }
  gst_buffer_unmap(buf, &in_map_info);
  return GST_FLOW_OK;
}

int free_buffer ( enum vdec_buffer buffer_dir,Gstqcvideodec *decoder_context)
{
  unsigned int buffercount = 0,i=0;
  struct vdec_bufferpayload *ptemp = NULL;
  struct vdec_ioctl_msg ioctl_msg = {NULL,NULL};
  struct vdec_setbuffer_cmd setbuffers;
  Gstqcvideodec *dec = GST_QCVIDEODEC (decoder_context);
  g_print("\nfree_buffer is called :: \n");
  if (dec == NULL)
  {
    return -1;
  }

  if (buffer_dir == VDEC_BUFFER_TYPE_INPUT && dec->ptr_inputbuffer)
  {
    buffercount = dec->input_buffer.actualcount;
    ptemp = dec->ptr_inputbuffer;

    for (i=0;i<buffercount;i++)
    {
      if (ptemp [i].pmem_fd != -1)
      {
        munmap ( ptemp [i].bufferaddr,ptemp [i].mmaped_size);
        ptemp [i].bufferaddr = NULL;
        close (ptemp [i].pmem_fd);
      }
    }
    free (dec->ptr_inputbuffer);
    dec->ptr_inputbuffer = NULL;
  }
  else if ( buffer_dir == VDEC_BUFFER_TYPE_OUTPUT )
  {
    buffercount = dec->output_buffer.actualcount;
    ptemp = dec->ptr_outputbuffer;

    /* free mv buffers */
    if(h264_mv_buff.pmem_fd > 0)
    {
      if(ioctl(dec->video_driver_fd, VDEC_IOCTL_FREE_H264_MV_BUFFER,NULL) < 0)
        g_print("VDEC_IOCTL_FREE_H264_MV_BUFFER failed");
      munmap(h264_mv_buff.buffer, h264_mv_buff.size);

      if (close(dec->h264_mv.fd_ion_data.fd)) {
       g_print("\n ION: close(%d) failed",
          dec->h264_mv.fd_ion_data.fd);
     }
     if(ioctl(dec->h264_mv.ion_device_fd,ION_IOC_FREE,
             &dec->h264_mv.ion_alloc_data.handle)) {
       g_print("\n ION: free failed, dev_fd = %d, handle = 0x%p",
          dec->h264_mv.ion_device_fd, dec->h264_mv.ion_alloc_data.handle);
     }
     dec->h264_mv.ion_device_fd = -1;
     dec->h264_mv.ion_alloc_data.handle = NULL;
     dec->h264_mv.fd_ion_data.fd = -1;

//      g_print(" Cleaning H264_MV buffer of size %d",h264_mv_buff.size);
      h264_mv_buff.pmem_fd = -1;
      h264_mv_buff.offset = 0;
      h264_mv_buff.size = 0;
      h264_mv_buff.count = 0;
      h264_mv_buff.buffer = NULL;
    }
    /* free output buffers */
    ioctl_msg.in = &dec->output_buffer;
    ioctl_msg.out = NULL;

    for (i=0;i<buffercount;i++)
    {
      if (ptemp [i].pmem_fd != -1)
      {
        setbuffers.buffer_type = VDEC_BUFFER_TYPE_OUTPUT;
        memcpy (&setbuffers.buffer,&dec->ptr_outputbuffer[i],sizeof (struct vdec_bufferpayload));
        ioctl_msg.in  = &setbuffers;
        ioctl_msg.out = NULL;

        if (ioctl (dec->video_driver_fd, VDEC_IOCTL_FREE_BUFFER,
	          &ioctl_msg) < 0)
        {
          g_print("\n Release output buffer failed in VCD");
        }
        munmap ( ptemp [i].bufferaddr,ptemp [i].mmaped_size);
        ptemp [i].bufferaddr = NULL;
        close (ptemp [i].pmem_fd);
      }
    }
    if (dec->ptr_respbuffer)
    {
      free (dec->ptr_respbuffer);
      dec->ptr_respbuffer = NULL;
    }
    if(dec->ptr_outputbuffer)
    {
      free (dec->ptr_outputbuffer);
      dec->ptr_outputbuffer = NULL;
    }
  }
  return 1;
}

int ion_allocate_buffer (enum vdec_buffer buffer_dir,Gstqcvideodec *decoder_cxt)
{
  struct vdec_setbuffer_cmd setbuffers;
  struct vdec_bufferpayload **ptemp = NULL;
  struct vdec_ioctl_msg ioctl_msg = {NULL,NULL};
  unsigned int buffercount = 0,i=0,alignedsize=0;
  unsigned int buffersize = 0;
  struct ion_allocation_data *alloc_data;
  int rc = -1;
  int fd = -1;
  int pmem_fd = -1;
  unsigned char *buf_addr = NULL;
  int ii;
  Gstqcvideodec *decode_context = GST_QCVIDEODEC (decoder_cxt);

  if ( decode_context == NULL)
  {
    g_print ("\nallocate_buffer: context is NULL");
    return -1;
  }

  if ( buffer_dir == VDEC_BUFFER_TYPE_INPUT )
  {
    /*Check if buffers are allocated*/
    if (decode_context->ptr_inputbuffer != NULL)
    {
      g_print ("\nallocate_buffer: decode_context->ptr_inputbuffer is set");
      return -1;
    }
    g_print("\n Allocate i/p buffer Header: Cnt(%d) Sz(%d) \n",
                  decode_context->input_buffer.actualcount,decode_context->input_buffer.buffer_size);

    decode_context->ptr_inputbuffer = (struct vdec_bufferpayload *) \
          calloc ((sizeof (struct vdec_bufferpayload)),decode_context->input_buffer.actualcount);
    if (decode_context->ptr_inputbuffer == NULL)
    {
      g_print("\n ptr_inputbuffer allocated FAIL ---\n");
      return -1;
    }
    decode_context->ip_buf_ion_info = (struct vdec_ion *) \
             calloc ((sizeof (struct vdec_ion)),decode_context->input_buffer.actualcount);

    if (decode_context->ip_buf_ion_info == NULL)
    {
      g_print("\n ip_buf_ion_info allocated FAIL ---\n");
      return -1;
    }
    for (i=0; i < decode_context->input_buffer.actualcount; i++)
    {
      decode_context->ptr_inputbuffer [i].pmem_fd = -1;
      decode_context->ip_buf_ion_info[i].ion_device_fd = -1;
    }

    for(i=0;i < decode_context->input_buffer.actualcount; i++)
    {
      struct ion_allocation_data *alloc_data = &decode_context->ip_buf_ion_info[i].ion_alloc_data;
      struct ion_fd_data *fd_data            = &decode_context->ip_buf_ion_info[i].fd_ion_data;
      fd = decode_context->m_vdec_ion_devicefd;
      alloc_data->len = decode_context->input_buffer.buffer_size;
      alloc_data->flags = 0x1;
      alloc_data->align = 2048;
      alloc_data->heap_mask = 0x2000000;

      rc = ioctl(fd,ION_IOC_ALLOC,alloc_data);
      if (rc || !alloc_data->handle) {
		g_print("\n ION ALLOC failed, fd = %d, rc = %d, handle = 0x%p, "
                       "errno ", fd, rc, alloc_data->handle);
		alloc_data->handle = NULL;
		return -1;
      }
      g_print("ION memory allocated successfully \n");
      fd_data->handle = alloc_data->handle;
      rc = ioctl(fd,ION_IOC_MAP,fd_data);
      if (rc) {
        g_print("\n ION MAP failed, fd = %d, handle = 0x%p, errno =",
			fd, fd_data->handle);
        fd_data->fd = -1;
        return -1;
      }

      decode_context->ip_buf_ion_info[i].ion_device_fd = fd;
      pmem_fd = decode_context->ip_buf_ion_info[i].fd_ion_data.fd;
      buf_addr = (unsigned char *)mmap(NULL,
          decode_context->input_buffer.buffer_size,
          PROT_READ|PROT_WRITE, MAP_SHARED, pmem_fd, 0);
      if (buf_addr == MAP_FAILED)
      {
        pmem_fd = -1;
        g_print("\n Map Failed to allocate input buffer");
        return -1;
      }
      decode_context->ptr_inputbuffer [i].bufferaddr = buf_addr;
      decode_context->ptr_inputbuffer [i].pmem_fd = pmem_fd;
      decode_context->ptr_inputbuffer [i].buffer_len = decode_context->input_buffer.buffer_size;
      decode_context->ptr_inputbuffer [i].mmaped_size = decode_context->input_buffer.buffer_size;
      decode_context->ptr_inputbuffer [i].offset = 0;

      setbuffers.buffer_type = VDEC_BUFFER_TYPE_INPUT;
      memcpy (&setbuffers.buffer,&decode_context->ptr_inputbuffer [i],sizeof(struct vdec_bufferpayload));
      ioctl_msg.in  = &setbuffers;
      ioctl_msg.out = NULL;

      if (ioctl (decode_context->video_driver_fd,VDEC_IOCTL_SET_BUFFER,
	         &ioctl_msg) < 0)
      {
        g_print("\n Set Buffers Failed");
        return -1;
      }
      g_print("\ninput  ion_alloc: buf_addr = %p, len = %d, size = %d, \n",\
		buf_addr,decode_context->input_buffer.buffer_size,decode_context->input_buffer.buffer_size);
    }/* for loop*/
    g_print ("\nInput buffers ion_allocate_buffer: Success");
  } /* VDEC_BUFFER_TYPE_INPUT  */
  if( buffer_dir == VDEC_BUFFER_TYPE_OUTPUT )
  {
    g_print("\n\nAllocate o/p buffer Header: Cnt(%d) Sz(%d)",
      decode_context->output_buffer.actualcount,
      decode_context->output_buffer.buffer_size);

    decode_context-> ptr_outputbuffer = (struct vdec_bufferpayload *)\
      calloc (sizeof(struct vdec_bufferpayload),
      decode_context->output_buffer.actualcount);

    decode_context->ptr_respbuffer = (struct vdec_output_frameinfo  *)\
      calloc (sizeof (struct vdec_output_frameinfo),
      decode_context->output_buffer.actualcount);

    decode_context->op_buf_ion_info = (struct vdec_ion *)\
      calloc (sizeof(struct vdec_ion),
      decode_context->output_buffer.actualcount);

    for(i=0; i < decode_context->output_buffer.actualcount ; i++)
    {
      decode_context->ptr_outputbuffer[i].pmem_fd = -1;
      decode_context->op_buf_ion_info[i].ion_device_fd =-1;
      /*Create a mapping between buffers*/
      decode_context->ptr_respbuffer[i].client_data = (void *)\
                                            &decode_context->ptr_outputbuffer[i];
    }
    for (i=0; i< decode_context->output_buffer.actualcount; i++)
    {
      struct ion_allocation_data *alloc_data = &decode_context->op_buf_ion_info[i].ion_alloc_data;
      struct ion_fd_data *fd_data            = &decode_context->op_buf_ion_info[i].fd_ion_data;
      fd = decode_context->m_vdec_ion_devicefd;
      alloc_data->len = decode_context->output_buffer.buffer_size;
      alloc_data->flags = 0x1;
      alloc_data->align = 8192;
      alloc_data->heap_mask = 0x2000000;
      rc = ioctl(fd,ION_IOC_ALLOC,alloc_data);

      if (rc || !alloc_data->handle) {
        g_print("\n ION ALLOC failed, fd = %d, rc = %d, handle = 0x%p, "
                       "errno ", fd, rc, alloc_data->handle);
        alloc_data->handle = NULL;
        return -1;
      }
      fd_data->handle = alloc_data->handle;
      rc = ioctl(fd,ION_IOC_MAP,fd_data);
	if (rc) {
		g_print("\n ION MAP failed, fd = %d, handle = 0x%p, errno",
				fd, fd_data->handle);
        fd_data->fd = -1;
	return -1;
      }

      decode_context->op_buf_ion_info[i].ion_device_fd = fd;
      pmem_fd = decode_context->op_buf_ion_info[i].fd_ion_data.fd;
      buf_addr = (unsigned char *)mmap(NULL,
          decode_context->output_buffer.buffer_size,
          PROT_READ|PROT_WRITE, MAP_SHARED, pmem_fd, 0);
      if (buf_addr == MAP_FAILED)
      {
        pmem_fd = -1;
        g_print("\n Map Failed to allocate input buffer");
        return -1;
      }
      decode_context->ptr_outputbuffer [i].bufferaddr = buf_addr;
      decode_context->ptr_outputbuffer [i].pmem_fd = pmem_fd;
      decode_context->ptr_outputbuffer [i].buffer_len = decode_context->output_buffer.buffer_size;
      decode_context->ptr_outputbuffer [i].mmaped_size = decode_context->output_buffer.buffer_size;
      decode_context->ptr_outputbuffer [i].offset = 0;

      setbuffers.buffer_type = VDEC_BUFFER_TYPE_OUTPUT;
      memcpy (&setbuffers.buffer,&decode_context->ptr_outputbuffer [i],sizeof(struct vdec_bufferpayload));
      ioctl_msg.in  = &setbuffers;
      ioctl_msg.out = NULL;

      if (ioctl (decode_context->video_driver_fd,VDEC_IOCTL_SET_BUFFER,
	         &ioctl_msg) < 0)
      {
        g_print("\n Set Buffers Failed");
        return -1;
      }
      g_print("\noutput ion_alloc: buf_addr = %p, len = %d, size = %d, \n",\
		buf_addr,decode_context->output_buffer.buffer_size,decode_context->output_buffer.buffer_size);

    } /* for loop */
    g_print ("\nprasanth --------- output ion_allocate_buffer: Success");
  } /* VDEC_BUFFER_TYPE_OUTPUT */
  return 1;
}
int vdec_alloc_h264_mv(Gstqcvideodec *decoder_cxt)
{
  int pmem_fd = -1,fd=-1,rc=-1;
  int width, height, size, alignment;
  void *buf_addr = NULL;
  struct vdec_ioctl_msg ioctl_msg;
 // struct pmem_allocation allocation;
  struct vdec_h264_mv h264_mv;
  struct vdec_mv_buff_size mv_buff_size;
//  struct video_decoder_context *decode_context = NULL;
  Gstqcvideodec *decode_context = GST_QCVIDEODEC (decoder_cxt);
 // decode_context = (struct video_decoder_context *) context;

  decode_context->video_resoultion.stride = decode_context->video_resoultion.frame_width;
  decode_context->video_resoultion.scan_lines = decode_context->video_resoultion.frame_height;

  mv_buff_size.width = decode_context->video_resoultion.stride;
  mv_buff_size.height = decode_context->video_resoultion.scan_lines>>2;

  ioctl_msg.in = NULL;
  ioctl_msg.out = (void*)&mv_buff_size;

  if (ioctl (decode_context->video_driver_fd,VDEC_IOCTL_GET_MV_BUFFER_SIZE, (void*)&ioctl_msg) < 0)
  {
    g_print("\n GET_MV_BUFFER_SIZE Failed for width: %d, Height %d" ,
      mv_buff_size.width, mv_buff_size.height);
    return -1;
  }

  g_print("\nGET_MV_BUFFER_SIZE returned: Size: %d and alignment: %d",
                    mv_buff_size.size, mv_buff_size.alignment);

  size = mv_buff_size.size * decode_context->output_buffer.actualcount;
  alignment = mv_buff_size.alignment;

  g_print("\nEntered vdec_alloc_h264_mv act_width: %d, act_height: %d, size: %d, alignment %d",
                   decode_context->video_resoultion.frame_width, decode_context->video_resoultion.frame_height,size,alignment);

  struct ion_allocation_data *alloc_data = &decode_context->h264_mv.ion_alloc_data;
  struct ion_fd_data *fd_data            = &decode_context->h264_mv.fd_ion_data;
  fd = decode_context->m_vdec_ion_devicefd;
  alloc_data->len = size;
  alloc_data->flags = 0x1;
  alloc_data->align = 8196;
  alloc_data->heap_mask = 0x2000000;
  rc = ioctl(fd,ION_IOC_ALLOC,alloc_data);
  if (rc || !alloc_data->handle) {
    g_print("\n ION ALLOC failed, fd = %d, rc = %d, handle = 0x%p, "
                       "errno ", fd, rc, alloc_data->handle);
    alloc_data->handle = NULL;
    return -1;
  }
  fd_data->handle = alloc_data->handle;
  rc = ioctl(fd,ION_IOC_MAP,fd_data);
  if (rc) {
    g_print("\n ION MAP failed, fd = %d, handle = 0x%p, errno =",
			fd, fd_data->handle);
    fd_data->fd = -1;
    return -1;
  }
  decode_context->h264_mv.ion_device_fd = fd;
  pmem_fd = decode_context->h264_mv.fd_ion_data.fd;

  buf_addr = mmap(NULL, size,
                   PROT_READ | PROT_WRITE,
                   MAP_SHARED, pmem_fd, 0);

  if (buf_addr == (void*) MAP_FAILED)
  {
    pmem_fd = -1;
    g_print("Error returned in allocating recon buffers buf_addr: %p\n",buf_addr);
    return -1;
  }
  g_print("Allocated virt:%p, FD: %d of size %d count: %d", buf_addr,
                   pmem_fd, size, decode_context->output_buffer.actualcount);

  h264_mv.size = size;
  h264_mv.count = decode_context->output_buffer.actualcount;
  h264_mv.pmem_fd = pmem_fd;
  h264_mv.offset = 0;

  ioctl_msg.in = (void*)&h264_mv;
  ioctl_msg.out = NULL;

  if (ioctl (decode_context->video_driver_fd,VDEC_IOCTL_SET_H264_MV_BUFFER, (void*)&ioctl_msg) < 0)
  {
    g_print("Failed to set the H264_mv_buffers\n");
    return -1;
  }

  h264_mv_buff.buffer = (unsigned char *) buf_addr;
  h264_mv_buff.size = size;
  h264_mv_buff.count = decode_context->output_buffer.actualcount;
  h264_mv_buff.offset = 0;
  h264_mv_buff.pmem_fd = pmem_fd;
  g_print("Saving virt:%p, FD: %d of size %d count: %d", h264_mv_buff.buffer,
                   h264_mv_buff.pmem_fd, h264_mv_buff.size, decode_context->output_buffer.actualcount);
  return 1;
}

int allocate_reconfig_buff(Gstqcvideodec *dec)
{
  struct vdec_ioctl_msg ioctl_msg = {NULL,NULL};
//  struct video_decoder_context *decode_context = NULL;
  struct vdec_input_frameinfo frameinfo;
  struct vdec_fillbuffer_cmd fillbuffer;
  unsigned int i = 0;
  unsigned int data_len =0;
  Gstqcvideodec *decode_context = GST_QCVIDEODEC (dec);

  memset ((unsigned char*)&frameinfo,0,sizeof (struct vdec_input_frameinfo));
  memset ((unsigned char*)&fillbuffer,0,sizeof (struct vdec_fillbuffer_cmd));

//  decode_context = (struct video_decoder_context *) context;
  decode_context->output_buffer.buffer_type = VDEC_BUFFER_TYPE_OUTPUT;
  ioctl_msg.in = NULL;
  ioctl_msg.out = &decode_context->output_buffer;

  if (ioctl (decode_context->video_driver_fd,VDEC_IOCTL_GET_BUFFER_REQ,
         (void*)&ioctl_msg) < 0)
  {
    g_print("\n 2nd time Requesting for output buffer requirements failed");
    return -1;
  }

  g_print("\n 2nd time output_buffer Size=%d min count =%d actual count = %d, maxcount = %d,alignment = %d,buf_poolid= %d,meta_buffer_size=%d\n\n",\
              decode_context->output_buffer.buffer_size,\
              decode_context->output_buffer.mincount,\
              decode_context->output_buffer.actualcount,\
              decode_context->output_buffer.maxcount,\
              decode_context->output_buffer.alignment,\
              decode_context->output_buffer.buf_poolid,\
              decode_context->output_buffer.meta_buffer_size);
   vdec_alloc_h264_mv(decode_context);
   if ((ion_allocate_buffer(VDEC_BUFFER_TYPE_OUTPUT,
                      decode_context)== -1))
   {
     g_print("\n Error in output Buffer allocation");
   }
  i = 0;
  while (i < decode_context->output_buffer.mincount)
  {
    fillbuffer.buffer.buffer_len =
                               decode_context->ptr_outputbuffer [i].buffer_len;
    fillbuffer.buffer.bufferaddr =
                               decode_context->ptr_outputbuffer [i].bufferaddr;
    fillbuffer.buffer.offset =
                               decode_context->ptr_outputbuffer [i].offset;
    fillbuffer.buffer.pmem_fd =
                               decode_context->ptr_outputbuffer [i].pmem_fd;
    fillbuffer.client_data = (void *)&decode_context->ptr_respbuffer[i];
    g_print ("\n Client Data on output = %p and bufferaddr = %p",fillbuffer.client_data,decode_context->ptr_outputbuffer [i].bufferaddr);
    ioctl_msg.in = &fillbuffer;
    ioctl_msg.out = NULL;

    if (ioctl (decode_context->video_driver_fd,
           VDEC_IOCTL_FILL_OUTPUT_BUFFER,&ioctl_msg) < 0)
    {
      g_print("\n Decoder frame failed");
      return -1;
    }
    i++;
  }


  return 1;
}

static void* video_thread (Gstqcvideodec *decoder_cxt)
{
//   struct Gstqcvideodec *decode_context = NULL;
   struct video_msgq *queueitem = NULL;
   struct vdec_ioctl_msg ioctl_msg = {NULL,NULL};
   struct vdec_input_frameinfo frameinfo;
   struct vdec_fillbuffer_cmd fillbuffer;
   struct vdec_output_frameinfo *outputbuffer = NULL;
   unsigned int data_len =0;
   struct vdec_bufferpayload *tempbuffer = NULL;
   GstBuffer *outbuf = NULL;
   GstMemory *memory;
   GstMapInfo info;
   GstFlowReturn ret = GST_FLOW_OK;
   int leng = 0;
   GstVideoCodecFrame out_frame;
   GstVideoFrame vframe;
   int first_frm = 0;
   int input_header = 0;
   GstVideoCodecFrame *frame;
   GstMapInfo map = GST_MAP_INFO_INIT;
   GstCaps *caps; 
   gchar *caps_data;
  // guint8 *ptr;
  Gstqcvideodec *decode_context = GST_QCVIDEODEC (decoder_cxt);

  g_print("\n              video thread created successfully");
   if (decode_context == NULL)
   {
     g_print("\n video thread recieved NULL context");
     return NULL;
   }
   /*To-Do we need to give the decoded data to the down stream element */
  // decode_context = (struct Gstqcvideodec *) context;

   /* Thread function which will accept commands from async thread
    * or main thread
   */
   while (1)
   {
      queueitem = queue_get_cmd (&decode_context->queue_context);
      if (queueitem != NULL)
      {
        switch (queueitem->cmd)
        {
        case VDEC_MSG_EVT_HW_ERROR:
          g_print("\n FATAL ERROR ");
          break;
        case VDEC_MSG_RESP_INPUT_FLUSHED:
          break;
        case VDEC_MSG_RESP_OUTPUT_FLUSHED:
          break;
        case VDEC_MSG_RESP_START_DONE:
          g_print("\n                   recived start done command");
            sem_post (&decode_context->sem_synchronize);
          break;

        case VDEC_MSG_RESP_STOP_DONE:
          g_print("\n                  recieved stop done");
          sem_post (&decode_context->sem_synchronize);
          break;

        case VDEC_MSG_RESP_INPUT_BUFFER_DONE:

          temp_input_buffer = (struct vdec_bufferpayload *)queueitem->clientdata;
          if (temp_input_buffer == NULL)
          {
            g_print("\n FATAL ERROR input buffer address is bad : %p",queueitem->clientdata);
            sem_post (&decode_context->sem_synchronize);
            break;
          }
          /*To-do read the next frame*/
          g_print("\n          VDEC_MSG_RESP_INPUT_BUFFER_DONE Input buffer done for index : = %d", total_frames);
          if(input_header != 0)
          {
            total_frames++;
          }
          else
            input_header = 1;
 
         sem_post(&decode_context->sem_input_buf_done);
          break;

        case VDEC_MSG_EVT_CONFIG_CHANGED:
          reconfig =1;
          g_print("\n             Got VDEC_MSG_EVT_CONFIG_CHANGED \n");
          ioctl_msg.in = &decode_context->output_buffer;
          ioctl_msg.out = NULL;
          if (ioctl(decode_context->video_driver_fd, VDEC_IOCTL_CMD_FLUSH, &ioctl_msg) < 0)
          {
	    g_print("\n >>>>>>>>>>> Flush Port  Failed ");
          }
          (void)free_buffer(VDEC_BUFFER_TYPE_OUTPUT,decode_context);
          break;

        case VDEC_MSG_RESP_OUTPUT_BUFFER_DONE:
      //    g_print("\n\n        VDEC_MSG_RESP_OUTPUT_BUFFER_DONE in video thread # 1\n");
         GST_VIDEO_DECODER_STREAM_LOCK (decoder_cxt);
         pthread_mutex_lock(&read_lock);
         outputbuffer = (struct vdec_output_frameinfo *)\
                              queueitem->clientdata;
          if (outputbuffer == NULL || outputbuffer->bufferaddr == NULL ||
                   outputbuffer->client_data == NULL
           )
         {
           g_print("\n FATAL ERROR output buffer is bad");
           g_print("\nValues outputbuffer = %p",outputbuffer);
           if (outputbuffer != NULL)
           {
           g_print("\nValues outputbuffer->bufferaddr = %p",\
                       outputbuffer->bufferaddr);
           g_print("\nValues outputbuffer->client_data = %p",\
                       outputbuffer->client_data);
           }
           sem_post (&decode_context->sem_synchronize);
           break;
         }

       //   g_print("\n\n                   video_thread VDEC_MSG_RESP_OUTPUT_BUFFER_DONE in video thread outputbuffer->len: %d\n",outputbuffer->len);
         if (outputbuffer->len == 0)
         {
           g_print("\n                   Filled Length is zero Close decoding");
           sem_post (&decode_context->sem_synchronize);
           break;
         }
 //        if(outbuf == NULL)
 /*        if(gst_pad_is_linked (decode_context->srcpad) != TRUE)
         {
           g_print("\n ----- pad is not linked ----\n");
         }
        {
         outbuf = gst_buffer_new();
         memory = gst_allocator_alloc (NULL, outputbuffer->len, NULL);
         gst_buffer_append_memory(outbuf, memory);
                  leng = gst_buffer_get_size(outbuf);
         g_print("\n--------------------------11111 leng = %d\n",leng);
        }
         gst_buffer_map (outbuf, &info, GST_MAP_WRITE);
         memcpy (info.data, outputbuffer->bufferaddr, info.size);
     //     leng = gst_buffer_get_size(outbuf);
      //    gst_buffer_ref(outbuf); 

  /*       if (outputBufferFile != NULL)
         {
           g_print("\nwriting data to output11.yuv file\n");
           fwrite (info.data,1,info.size,outputBufferFile);
 //          fwrite (outputbuffer->bufferaddr,1,outputbuffer->len,outputBufferFile);
         }
   */      
    //      g_frame2 = gst_video_decoder_allocate_output_frame();
         if(first_frm !=0)
         {
          
          g_frame = gst_video_decoder_get_frame(decode_context,first_frm);
          g_print("\n                    ************************************************* : %d\n",first_frm);
/*          if(g_frame->output_buffer)
           {
            g_print("\n--------- g_frame->output_buffer is not null ---------\n");
            gst_buffer_unref (g_frame1->output_buffer);
            g_frame1->output_buffer = NULL;
           }

            
          if(first_frm == 1)
          { g_frame = g_frame1 ;}
          if(first_frm == 2)
          { g_frame = g_frame2 ;}
          if(first_frm == 3)
          { g_frame = g_frame3 ;}

          g_print("\n                    ************************************************* : %d\n",first_frm);
          g_print("\n                    video_thread writing data to output11.yuv file\n");
          g_print("\n                    video_thread system_frame_number : %d , %d, %d, %d \n",g_frame->system_frame_number,g_frame->decode_frame_number,g_frame->presentation_frame_number,g_frame->distance_from_sync);
          g_print("\n                    video_thread frame time : %lld , %lld , %lld , %lld \n",g_frame->dts,g_frame->pts,g_frame->duration,g_frame->deadline);
          g_print("\n                    video_thread input address : %p , %p \n",g_frame->input_buffer,g_frame->output_buffer);
          g_print("\n                    video_thread input size : %ld \n",decode_context->output_state->info.size);
          g_print("\n                    video_thread par_n : %d ,par_d : %d , fps_n : %d , fps_d : %d \n",\
                                                                                          decode_context->output_state->info.par_n,\
                                                                                          decode_context->output_state->info.par_d,\
											  decode_context->output_state->info.fps_n,\
											  decode_context->output_state->info.fps_d);
 
          caps = decode_context->output_state->caps;
          caps_data = gst_caps_to_string(caps);
           g_print("\n caps_data : %s \n",caps_data);
          g_print("\n                    *************************************************  **\n");
*/
          ret = gst_video_decoder_allocate_output_frame(decode_context,g_frame);
         // outbuf = gst_video_decoder_allocate_output_buffer(GST_VIDEO_DECODER (decoder_cxt));
 /*         if(outbuf !=NULL)
          {
           g_print("\n                   memory allocated for outbuf \n");
          }
          if(ret != GST_FLOW_OK)
          {
              g_print("\n                   not able to allocate memory GST_FLOW_NOT_OK \n");
          }
          else
              g_print("\n                      !!!!!!! able to allocate memory GST_FLOW_OK : %p \n",g_frame->output_buffer);
 */   
       /*   if (!gst_video_frame_map (&vframe,&decode_context->output_state->info, g_frame->output_buffer,GST_MAP_READWRITE))
          {
              g_print("\n                 not able to map \n"); 
          }
          else
              g_print("\n             mapped successfully \n");

       */
         if (!gst_buffer_map (g_frame->output_buffer, &map, GST_MAP_WRITE))
         {
             g_print("\n             not able to mapped successfully \n");
         } 
         memcpy (map.data,outputbuffer->bufferaddr, map.size);
         gst_buffer_unmap (g_frame->output_buffer, &map);
 //            g_print("\n            data copied to output buffer\n");
         ret = gst_video_decoder_finish_frame(decode_context,g_frame);

 /*        if(ret == GST_FLOW_CUSTOM_SUCCESS_2)
         {
           g_print("\nfinish_frame -------------------------- GST_FLOW_CUSTOM_SUCCESS_2 \n");
         }
	if(ret == GST_FLOW_CUSTOM_SUCCESS_1)
         {
           g_print("\nfinish_frame -------------------------- GST_FLOW_CUSTOM_SUCCESS_1 \n");
         }
	if(ret == GST_FLOW_CUSTOM_SUCCESS)
         {
           g_print("\nfinish_frame -------------------------- GST_FLOW_CUSTOM_SUCCESS \n");
         }
	if(ret == GST_FLOW_OK)
         {
           g_print("\nfinish_frame-------------------------- GST_FLOW_OK \n");
         }
	if(ret == GST_FLOW_NOT_LINKED) 
         {
           g_print("\nfinish_frame -------------------------- GST_FLOW_NOT_LINKED \n");
         }
	if(ret == GST_FLOW_FLUSHING)
         {
           g_print("\nfinish_frame -------------------------- GST_FLOW_FLUSHING \n");
         }
	if(ret == GST_FLOW_EOS)
         {
           g_print("\nfinish_frame -------------------------- GST_FLOW_EOS \n");
         }
	if(ret == GST_FLOW_NOT_NEGOTIATED)
         {
           g_print("\nfinish_frame -------------------------- GST_FLOW_NOT_NEGOTIATED \n");
         }
	if(ret == GST_FLOW_ERROR)
         {
           g_print("\nfinish_frame -------------------------- GST_FLOW_ERROR \n");
         }
	if(ret == GST_FLOW_NOT_SUPPORTED)
         {
           g_print("\nfinish_frame -------------------------- GST_FLOW_NOT_SUPPORTED \n");
         }
         //gst_video_frame_unmap (&vframe);
         //gst_buffer_unref (g_frame1->output_buffer);
*/
         //usleep(500*1000);
 //        sem_post (&decode_context->sem_output_buf_done);
         }
         else
         {
         g_print("\n*************************************************: %d\n",first_frm);
  //       g_print("\nThis is the first frame..ignore\n");
  //       g_print("\n*************************************************\n");
         }
         first_frm++;
         tempbuffer = (struct vdec_bufferpayload *)\
                     outputbuffer->client_data;

         fillbuffer.buffer.buffer_len = tempbuffer->buffer_len;
         fillbuffer.buffer.bufferaddr = tempbuffer->bufferaddr;
         fillbuffer.buffer.offset = tempbuffer->offset;
         fillbuffer.buffer.pmem_fd = tempbuffer->pmem_fd;
         fillbuffer.client_data = (void *)outputbuffer;

         ioctl_msg.in = &fillbuffer;
         ioctl_msg.out = NULL;
         //g_print("\n\nVDEC_MSG_RESP_OUTPUT_BUFFER_DONE in video thread # 4\n");
         if (ioctl (decode_context->video_driver_fd,
              VDEC_IOCTL_FILL_OUTPUT_BUFFER,&ioctl_msg) < 0)
         {
           g_print("\n Decoder frame failed");
           return NULL;
         }
         pthread_mutex_unlock(&read_lock);
         GST_VIDEO_DECODER_STREAM_UNLOCK (decoder_cxt);
         break;

        case VDEC_MSG_RESP_FLUSH_INPUT_DONE:
            g_print("\n Flush input complete");
          sem_post (&decode_context->sem_synchronize);
          break;

        case VDEC_MSG_RESP_FLUSH_OUTPUT_DONE:
          g_print("\n ---------- Flush output complete -----------------");
        if(reconfig == 1)
          {
            allocate_reconfig_buff(decode_context);
            g_print("\n ---------- reconfig set to 0 -----------------");
            reconfig = 0;
          }
          else
              sem_post (&decode_context->sem_synchronize);
          break;
        default :
          g_print("\n Video thread default case:: \n");
        }

        if (queueitem->cmd == VDEC_MSG_RESP_STOP_DONE)
        {
          g_print("\n Playback has ended thread will exit");
          return NULL;
        }
      }
      else
      {
        g_print("\n Error condition recieved NULL from Queue");
      }

   }
}

static void* async_thread (Gstqcvideodec *decoder_cxt)
{
 // struct video_decoder_context *decode_context = NULL;
  struct vdec_output_frameinfo *outputframe = NULL;
  struct video_msgq queueitem ;
  struct vdec_msginfo vdec_msg;
  struct vdec_ioctl_msg ioctl_msg = {NULL,NULL};
  int result = -1;
  Gstqcvideodec *decode_context = GST_QCVIDEODEC (decoder_cxt);

  if (decode_context == NULL)
  {
    g_print("\n aynsc thread recieved NULL context");
    return NULL;
  }
 // decode_context = (struct video_decoder_context *) context;
  g_print("\n Entering the async thread");

  while (1)
  {
    ioctl_msg.in = NULL;

    ioctl_msg.out = (void*)&vdec_msg;
    if (ioctl (decode_context->video_driver_fd,VDEC_IOCTL_GET_NEXT_MSG,\
         (void*)&ioctl_msg) < 0)
    {
      g_print("\n Error in ioctl read next msg");
    }
    else
    {
      g_print("\n\nasync_thread ioctl read next msg  code : %d",vdec_msg.msgcode);
      switch (vdec_msg.msgcode)
      {
      case VDEC_MSG_RESP_FLUSH_INPUT_DONE:
      case VDEC_MSG_RESP_FLUSH_OUTPUT_DONE:
      case VDEC_MSG_RESP_START_DONE:
      case VDEC_MSG_RESP_STOP_DONE:
      case VDEC_MSG_EVT_HW_ERROR:
        queueitem.cmd = vdec_msg.msgcode;
        queueitem.status = vdec_msg.status_code;
        queueitem.clientdata = NULL;
        break;

      case VDEC_MSG_RESP_INPUT_FLUSHED:
      case VDEC_MSG_RESP_INPUT_BUFFER_DONE:

        queueitem.cmd = vdec_msg.msgcode;
        queueitem.status = vdec_msg.status_code;
        queueitem.clientdata = (void *)\
            vdec_msg.msgdata.input_frame_clientdata;
        break;

      case VDEC_MSG_RESP_OUTPUT_FLUSHED:
      case VDEC_MSG_RESP_OUTPUT_BUFFER_DONE:
//        g_print("\n\nVDEC_MSG_RESP_OUTPUT_BUFFER_DONE \n");
        queueitem.cmd = vdec_msg.msgcode;
        queueitem.status = vdec_msg.status_code;
        outputframe = (struct vdec_output_frameinfo *)\
        vdec_msg.msgdata.output_frame.client_data;
//        g_print("\n\nVDEC_MSG_RESP_OUTPUT_BUFFER_DONE # 1\n");
        outputframe->bufferaddr = vdec_msg.msgdata.output_frame.bufferaddr;
        outputframe->framesize.bottom = \
        vdec_msg.msgdata.output_frame.framesize.bottom;
        outputframe->framesize.left = \
        vdec_msg.msgdata.output_frame.framesize.left;
        outputframe->framesize.right = \
        vdec_msg.msgdata.output_frame.framesize.right;
        outputframe->framesize.top = \
        vdec_msg.msgdata.output_frame.framesize.top;
//        g_print("\n\nVDEC_MSG_RESP_OUTPUT_BUFFER_DONE # 2\n");
        outputframe->framesize = vdec_msg.msgdata.output_frame.framesize;
        outputframe->len = vdec_msg.msgdata.output_frame.len;
        outputframe->time_stamp = vdec_msg.msgdata.output_frame.time_stamp;
        queueitem.clientdata = (void *)outputframe;
//        g_print("\n\nVDEC_MSG_RESP_OUTPUT_BUFFER_DONE # 3\n");
        break;
      default:
        g_print("\nIn Default of get next message %d",vdec_msg.msgcode);
        queueitem.cmd = vdec_msg.msgcode;
        queueitem.status = vdec_msg.status_code;
        queueitem.clientdata = NULL;
        break;
      }
      result = queue_post_cmdq (&decode_context->queue_context,&queueitem);
      while (result == 0)
      {
         result = queue_post_cmdq (&decode_context->queue_context,
                 &queueitem);
      }

      if (result == -1)
      {
        g_print("\n FATAL ERROR WITH Queue");
      }
    }
    if (vdec_msg.msgcode == VDEC_MSG_RESP_STOP_DONE)
    {
      /*Thread can exit at this point*/
      return NULL;
    }
  }
}

static gboolean
gst_qcvideodec_decide_allocation (GstVideoDecoder * decoder, GstQuery * query)
{
  GstBufferPool *pool;
  GstStructure *config;
#if 0
#if defined (USE_OMX_TARGET_RPI) && defined (HAVE_GST_GL)
  {
    GstCaps *caps;
    gint i, n;
    GstVideoInfo info;

    gst_query_parse_allocation (query, &caps, NULL);
    if (caps && gst_video_info_from_caps (&info, caps)
        && info.finfo->format == GST_VIDEO_FORMAT_RGBA) {
      gboolean found = FALSE;
      GstCapsFeatures *feature = gst_caps_get_features (caps, 0);
      /* Prefer an EGLImage allocator if available and we want to use it */
      n = gst_query_get_n_allocation_params (query);
      for (i = 0; i < n; i++) {
        GstAllocator *allocator;
        GstAllocationParams params;

        gst_query_parse_nth_allocation_param (query, i, &allocator, &params);
        if (allocator
            && g_strcmp0 (allocator->mem_type,
                GST_EGL_IMAGE_MEMORY_TYPE) == 0) {
          found = TRUE;
          gst_query_set_nth_allocation_param (query, 0, allocator, &params);
          while (gst_query_get_n_allocation_params (query) > 1)
            gst_query_remove_nth_allocation_param (query, 1);
          break;
        }
      }

      /* if try to negotiate with caps feature memory:EGLImage
       * and if allocator is not of type memory EGLImage then fails */
      if (feature
          && gst_caps_features_contains (feature,
              GST_CAPS_FEATURE_MEMORY_EGL_IMAGE) && !found) {
        return FALSE;
      }
    }
  }
#endif
#endif
  g_print("\n gst_qcvideodec_decide_allocation \n");
  if (!GST_VIDEO_DECODER_CLASS(gst_qcvideodec_parent_class)->decide_allocation (decoder, query))
    return FALSE;

  g_assert (gst_query_get_n_allocation_pools (query) > 0);
  gst_query_parse_nth_allocation_pool (query, 0, &pool, NULL, NULL, NULL);
  g_assert (pool != NULL);

  config = gst_buffer_pool_get_config (pool);
  if (gst_query_find_allocation_meta (query, GST_VIDEO_META_API_TYPE, NULL)) {
    gst_buffer_pool_config_add_option (config,GST_BUFFER_POOL_OPTION_VIDEO_META);
  }
  gst_buffer_pool_set_config (pool, config);
  gst_object_unref (pool);
  g_print("\n gst_qcvideodec_decide_allocation return TRUE\n");
  return TRUE;
}




/* GObject vmethod implementations */

/* initialize the qcvideodec's class */
static void
gst_qcvideodec_class_init (GstqcvideodecClass * klass)
{
  GObjectClass *gobject_class = (GObjectClass *) klass;
  GstElementClass *gstelement_class = (GstElementClass *) klass;
  GstVideoDecoderClass *video_decoder_class = GST_VIDEO_DECODER_CLASS (klass);

  g_print("\nclass_init Enter\n");
  gobject_class->set_property = gst_qcvideodec_set_property;
  gobject_class->get_property = gst_qcvideodec_get_property;

  g_object_class_install_property (gobject_class, PROP_SILENT,
      g_param_spec_boolean ("silent", "Silent", "Produce verbose output ?",
          FALSE, G_PARAM_READWRITE));

  gst_element_class_set_details_simple(gstelement_class,
    "qcvideodec",
    "FIXME:Generic",
    "FIXME:Generic Template Element",
    "c_kamuju <<user@hostname.org>>");

 //   gstelement_class->change_state = GST_DEBUG_FUNCPTR (gst_qcvideodec_change_state);

  video_decoder_class->start = GST_DEBUG_FUNCPTR (gst_qcvideodec_start);
  video_decoder_class->stop = GST_DEBUG_FUNCPTR (gst_qcvideodec_stop);
  video_decoder_class->set_format = GST_DEBUG_FUNCPTR (gst_qcvideodec_set_format);
  video_decoder_class->open = GST_DEBUG_FUNCPTR (gst_qcvideodec_open);
  video_decoder_class->close = GST_DEBUG_FUNCPTR (gst_qcvideodec_close);
  video_decoder_class->handle_frame = GST_DEBUG_FUNCPTR (gst_qcvideodec_handle_frame);
  video_decoder_class->finish = GST_DEBUG_FUNCPTR (gst_qcvideodec_finish);
  video_decoder_class->decide_allocation = GST_DEBUG_FUNCPTR (gst_qcvideodec_decide_allocation);

  gst_element_class_add_pad_template (gstelement_class,
      gst_static_pad_template_get (&src_factory));
  gst_element_class_add_pad_template (gstelement_class,
      gst_static_pad_template_get (&sink_factory));

  GST_DEBUG_CATEGORY_INIT (gst_qcvideodec_debug, "mpeg4dec", 0,
      "QC MPEG-4 Video Decoder");
  g_print("\nclass_init Exit\n");
}

/* initialize the new element
 * instantiate pads and add them to element
 * set pad calback functions
 * initialize instance structure
 */
static void
gst_qcvideodec_init (Gstqcvideodec * filter)
{
  g_print("\nqcvideodec_init Enter ----\n");
  filter->sinkpad = gst_pad_new_from_static_template (&sink_factory, "qcsink");
  gst_pad_set_event_function (filter->sinkpad,
                              GST_DEBUG_FUNCPTR(gst_qcvideodec_sink_event));
  gst_pad_set_chain_function (filter->sinkpad,
                              GST_DEBUG_FUNCPTR(gst_qcvideodec_chain));
  GST_PAD_SET_PROXY_CAPS (filter->sinkpad);
  gst_element_add_pad (GST_ELEMENT (filter), filter->sinkpad);

  filter->srcpad = gst_pad_new_from_static_template (&src_factory, "qcsrc");

  gst_pad_set_active(filter->srcpad, TRUE); 
  GST_PAD_SET_PROXY_CAPS (filter->srcpad);
  gst_element_add_pad (GST_ELEMENT (filter), filter->srcpad);
  gst_pad_set_active(filter->srcpad, TRUE);

  //gst_qcvideodec_open (filter);
  //gst_qcvideodec_set_format (filter,NULL);
   g_print("\nqcvideodec_init Exit ----\n");
  filter->silent = FALSE;
}

static void
gst_qcvideodec_set_property (GObject * object, guint prop_id,
    const GValue * value, GParamSpec * pspec)
{
  Gstqcvideodec *filter = GST_QCVIDEODEC (object);
  g_print("\ngst_qcvideodec_set_property +++++++++++++++++++++++++++++++++++++++++++++++++++++++++ ----\n");
  switch (prop_id) {
    case PROP_SILENT:
      filter->silent = g_value_get_boolean (value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

static void
gst_qcvideodec_get_property (GObject * object, guint prop_id,
    GValue * value, GParamSpec * pspec)
{
  Gstqcvideodec *filter = GST_QCVIDEODEC (object);
  g_print("\ngst_qcvideodec_get_property +++++++++++++++++++++++++++++++++++++++++++++++++++++++++ ----\n");
  switch (prop_id) {
    case PROP_SILENT:
      g_value_set_boolean (value, filter->silent);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

/* GstElement vmethod implementations */

/* this function handles sink events */
static gboolean
gst_qcvideodec_sink_event (GstPad * pad, GstObject * parent, GstEvent * event)
{
  gboolean ret;
  Gstqcvideodec *filter;
  int caps_len=0;
  gint width, height;
  const GstStructure *str;
  gchar *fmt = NULL;
  const GValue *framerate;

  filter = GST_QCVIDEODEC (parent);
  g_print("\ngst_qcvideodec_sink_event +++++++++++++++++++++++++++++++++++++++++++++++ event : %d----\n", event);
  switch (GST_EVENT_TYPE (event)) {
    case GST_EVENT_CAPS:
    {
      GstCaps * caps;

      gst_event_parse_caps (event, &caps);
      
      caps_len = gst_caps_get_size(caps);
      str = gst_caps_get_structure (caps, 0);
      gst_structure_get_int (str, "width", &width);
      gst_structure_get_int (str, "height", &height);
      fmt=gst_structure_get_string(str,"format");
      framerate = gst_structure_get_value (str, "framerate");
       g_print("\ngst_qcvideodec_sink_event fmt : %s ",fmt);
      g_print("\ngst_qcvideodec_sink_event +++++++++++++++++++++++++++++++++++++++++++++++++width : %d , Height : %d----\n",width,height);
      /* do something with the caps */

      /* and forward */
      ret = gst_pad_event_default (pad, parent, event);
      break;
    }
    default:
      ret = gst_pad_event_default (pad, parent, event);
      break;
  }
  
  return ret;
}

/* chain function
 * this function does the actual processing
 */
static GstFlowReturn
gst_qcvideodec_chain (GstPad * pad, GstObject * parent, GstBuffer * buf)
{
  Gstqcvideodec *decode_context;
  int size;
  int j=0;
  struct vdec_ioctl_msg ioctl_msg = {NULL,NULL};
  struct vdec_input_frameinfo frameinfo;
  struct vdec_fillbuffer_cmd fillbuffer;
  unsigned int data_len =0;
  GstMapInfo in_map_info = GST_MAP_INFO_INIT;

  decode_context = GST_QCVIDEODEC (parent);
  size = gst_buffer_get_size (buf);
  data_len = size;
   g_print ("\nprasanth buffer count : %d and size is : %d\n",cnt,size);
 // if (filter->silent == FALSE)
 //   g_print ("I'm plugged, therefore I'm in.\n");
  cnt++;


  gst_buffer_map(buf, &in_map_info, GST_MAP_READ);
 // memcpy(decode_context->ptr_inputbuffer [total_frames].bufferaddr,in_map_info.data,in_map_info.size);

  /*push input buffers*/
  if (total_frames < 1)//decode_context->input_buffer.mincount)
  {
  //  ((char*)decode_context->ptr_inputbuffer [total_frames].bufferaddr)[0]=0;
  //  ((char*)decode_context->ptr_inputbuffer [total_frames].bufferaddr)[1]=0;
  //  ((char*)decode_context->ptr_inputbuffer [total_frames].bufferaddr)[2]=0;
  //  ((char*)decode_context->ptr_inputbuffer [total_frames].bufferaddr)[3]=1;
    memcpy(decode_context->ptr_inputbuffer [total_frames].bufferaddr,in_map_info.data,in_map_info.size); 
    g_print("\n Read  Frame from File szie = %u",size);
    frameinfo.bufferaddr = decode_context->ptr_inputbuffer [total_frames].bufferaddr;
    frameinfo.offset = 0;
    frameinfo.pmem_fd = decode_context->ptr_inputbuffer [total_frames].pmem_fd;
    frameinfo.pmem_offset = decode_context->ptr_inputbuffer [total_frames].offset;
    frameinfo.datalen = data_len;
    frameinfo.client_data = (struct vdec_bufferpayload *)&decode_context->ptr_inputbuffer [total_frames];
    /*TODO: Time stamp needs to be updated*/
    ioctl_msg.in = &frameinfo;
    ioctl_msg.out = NULL;
    g_print ("\n input frame Client Data  address = %p and buff add : %p",frameinfo.client_data,frameinfo.bufferaddr);
    if (ioctl (decode_context->video_driver_fd,VDEC_IOCTL_DECODE_FRAME,
         &ioctl_msg) < 0)
    {
      g_print("\n Decoder frame failed");
      return -1;
    }
  }
  else
  {
   //      ((char *)temp_input_buffer->bufferaddr)[0]=0;
   //      ((char *)temp_input_buffer->bufferaddr)[1]=0;
   //      ((char *)temp_input_buffer->bufferaddr)[2]=0;
   //      ((char *)temp_input_buffer->bufferaddr)[3]=1;
         memcpy(temp_input_buffer->bufferaddr,in_map_info.data,in_map_info.size); 
          frameinfo.bufferaddr = temp_input_buffer->bufferaddr;
          frameinfo.offset = 0;
          frameinfo.pmem_fd = temp_input_buffer->pmem_fd;
          frameinfo.pmem_offset = temp_input_buffer->offset;
          frameinfo.datalen = data_len;
          frameinfo.client_data = (struct vdec_bufferpayload *)\
                       temp_input_buffer;

          ioctl_msg.in = &frameinfo;
          ioctl_msg.out = NULL;
          if (ioctl(decode_context->video_driver_fd,VDEC_IOCTL_DECODE_FRAME,
               &ioctl_msg) < 0)
          {
            g_print("\n Decoder frame failed");
            sem_post (&decode_context->sem_synchronize);
          }

          g_print("\n %d == Input buffer done send next buffer current value \n",total_frames);

  }
 // gst_buffer_unmap(buf, &in_map_info);

/*  for(j=0;j<8;j++)
  {
   g_print("\n hex value is : 0x%x \n",((char *)frameinfo.bufferaddr)[j]);
  }*/
//  g_print ("\n Wait for EOS");
  /*Wait for EOS or Error condition*/
//  sem_wait (&decode_context->sem_synchronize);
//  g_print ("\n Reached EOS");
 // total_frames++;
// Should wait till get the msg from vcd driver, i.e INPUT_DONE
  sem_wait(&decode_context->sem_input_buf_done);
//  sem_wait (&decode_context->sem_synchronize);

  return GST_FLOW_OK;
  /* just push out the incoming buffer without touching it */
//  return gst_pad_push (filter->srcpad, buf);
}


/* entry point to initialize the plug-in
 * initialize the plug-in itself
 * register the element factories and other features
 */
static gboolean
qcvideodec_init (GstPlugin * qcvideodec)
{
  /* debug category for fltering log messages
   *
   * exchange the string 'Template qcvideodec' with your description
   */
  GST_DEBUG_CATEGORY_INIT (gst_qcvideodec_debug, "qcvideodec",
      0, "Template qcvideodec");

 // gst_video_decoder_set_packetized (GST_VIDEO_DECODER (qcvideodec), FALSE);
 // gst_video_decoder_set_needs_format (GST_VIDEO_DECODER (qcvideodec), TRUE);

  return gst_element_register (qcvideodec, "qcvideodec", GST_RANK_NONE,
      GST_TYPE_QCVIDEODEC);
}

/* PACKAGE: this is usually set by autotools depending on some _INIT macro
 * in configure.ac and then written into and defined in config.h, but we can
 * just set it ourselves here in case someone doesn't use autotools to
 * compile this code. GST_PLUGIN_DEFINE needs PACKAGE to be defined.
 */
#ifndef PACKAGE
#define PACKAGE "myfirstqcvideodec"
#endif

/* gstreamer looks for this structure to register qcvideodecs
 *
 * exchange the string 'Template qcvideodec' with your qcvideodec description
 */
GST_PLUGIN_DEFINE (
    GST_VERSION_MAJOR,
    GST_VERSION_MINOR,
    qcvideodec,
    "Template qcvideodec",
    qcvideodec_init,
    VERSION,
    "LGPL",
    "GStreamer",
    "http://gstreamer.net/"
)
