
//定义ISUP消息
#define C_ISUP_IAM   0x01  //起始地址     ...........1
#define C_ISUP_SAM   0x02  //后继地址
#define C_ISUP_INR   0x03  //信息请求
#define C_ISUP_INF   0x04  //信息

#define C_ISUP_COT   0x05  //导通           ?

#define C_ISUP_ACM   0x06  //地址全      
#define C_ISUP_CON   0x07  //地址全并摘机   
#define C_ISUP_FOT   0x08  //前向传送
#define C_ISUP_ANM   0x09  //应答
#define C_ISUP_REL   0x0c  //释放        ............10
#define C_ISUP_SUS   0x0d  //暂停           
#define C_ISUP_RES   0x0e  //恢复           
#define C_ISUP_RLC   0x10  //释放完成  

#define C_ISUP_CCR   0x11  //导通检验请求   ?

#define C_ISUP_RSC   0x12  //电路复原
#define C_ISUP_BLO   0x13  //阻断
#define C_ISUP_UBL   0x14  //阻断解除       
#define C_ISUP_BLA   0x15  //阻断确认
#define C_ISUP_UBA   0x16  //阻断解除确认
#define C_ISUP_GRS   0x17  //群复原         ..............20
#define C_ISUP_CGB   0x18  //群阻断        
#define C_ISUP_CGU   0x19  //群阻断解除       
#define C_ISUP_CGBA  0x1a  //群阻断确认
#define C_ISUP_CGUA  0x1b  //群阻断解除证实

#define C_ISUP_CMRJ  0x1c  //呼叫改变拒绝  ? v88
#define C_ISUP_CMC   0x1d  //呼叫改变完成  ? v88
#define C_ISUP_CMR   0x1e  //呼叫改变请求  ? v88
#define C_ISUP_FAR   0x1f  //性能请求     ?
#define C_ISUP_FAA   0x20  //性能接受    ?
#define C_ISUP_FRJ   0x21  //性能拒绝    ?      ............30
#define C_ISUP_LBA   0x24  //环回证实        ?(china)
#define C_ISUP_DRS   0x27  //延迟释放     (china) ?v88
#define C_ISUP_PAM   0x28  //传递            ?

#define C_ISUP_GRA   0x29  //群复原证实    
#define C_ISUP_CQM   0x2a  //群询问           
#define C_ISUP_CQR   0x2b  //群询问响应        
#define C_ISUP_CPG   0x2c  //呼叫进展    

#define C_ISUP_UUI   0x2d  //用户-用户信息  

#define C_ISUP_UCIC  0x2e  //未分配的CIC  (china)
#define C_ISUP_CFN   0x2f  //混淆             ...................40

#define C_ISUP_OLM   0x30  //过负荷            ? (china)     
#define C_ISUP_CHG   0x31  //计费              ?
#define C_ISUP_NRM   0x32  //网络资源管理      ?
#define C_ISUP_FAC   0x33  //性能              ? 
#define C_ISUP_UPT   0x34  //用户部分测试消息  ?
#define C_ISUP_UPA   0x35  //用户部分可用消息  ?
#define C_ISUP_IDM   0x36  //识别请求      ?
#define C_ISUP_IDR   0x37  //识别响应      ?

#define C_ISUP_SGM   0x38  //分段消息      ?  

#define C_ISUP_LPP   0x40  //循环预防       ?   ..............50
#define C_ISUP_TLS   0xff  //话务员信号     ?
#define C_ISUP_MPM   0xfe  //计次脉冲       ?  52

//定义ISUP参数
#define C_ISUP_PARAM_ADI    0x2e   //Access Delivery Information   ?
#define C_ISUP_PARAM_AT     0x03   //Access Transport
#define C_ISUP_PARAM_ACL    0x2f   //Automatic congestion Level   ?
#define C_ISUP_PARAM_BCI    0x11   //Backward call Indicator
#define C_ISUP_PARAM_BGVNS  0x4d   //Backward GVNS           ?
#define C_ISUP_PARAM_CDI    0x36   //Call Diversion information  ?
#define C_ISUP_PARAM_CDTI   0x6e   //Call diversion treatment indicators ?
#define C_ISUP_PARAM_CHI    0x2d   //Call history information  ?
#define C_ISUP_PARAM_COTI   0x70   //Call offering treatment indicators ?
#define C_ISUP_PARAM_CF     0x01   //Call reference                ?   .....10
#define C_ISUP_PARAM_CTN    0x45   //Call transfer number      ?
#define C_ISUP_PARAM_CTR    0x43   //Call transfer reference   ?
#define C_ISUP_PARAM_CINN   0x6f   //Called IN number          ?
#define C_ISUP_PARAM_CDPN   0x04   //Called party number
#define C_ISUP_PARAM_CGPN   0x0a   //Calling party number
#define C_ISUP_PARAM_CPC    0x09   //Calling party's category  (5)
#define C_ISUP_PARAM_CI     0x12   //Cause indicators
#define C_ISUP_PARAM_CCSS   0x4b   //CCSS               ?
#define C_ISUP_PARAM_CPI    0x71   //Charged party identification  ?
#define C_ISUP_PARAM_CAP    0x25   //Circuit assignment map      ?   ....20
#define C_ISUP_PARAM_CGSMT  0x15   //Circuit group supervision message type
#define C_ISUP_PARAM_CSI    0x46   //Circuit state indicator
#define C_ISUP_PARAM_CUGIC  0x1a   //Closed user group interlock code  ?
#define C_ISUP_PARAM_CCR    0x79   //Collect call request   ?
#define C_ISUP_PARAM_CTI    0x72   //Conference treatment indicators ?
#define C_ISUP_PARAM_CN     0x21   //Connected number   ?
#define C_ISUP_PARAM_CR     0x0d   //Connection request  ?
#define C_ISUP_PARAM_CONI   0x10   //Continuity indicators  ?
#define C_ISUP_PARAM_CID    0x65   //Correlation id   ?
#define C_ISUP_PARAM_DI     0x73   //Display information         ......30
#define C_ISUP_PARAM_ECI    0x37   //Echo control information
#define C_ISUP_PARAM_EOP    0x00   //End of optional parameters
#define C_ISUP_PARAM_EI     0x44   //Event information     (10)
#define C_ISUP_PARAM_FI     0x18   //Facility indicator  ?
#define C_ISUP_PARAM_FCI    0x07   //Forward call indicators
#define C_ISUP_PARAM_FGVNS  0x4c   //Forward GVNS      ?
#define C_ISUP_PARAM_GD     0xc1   //Generic digits ?
#define C_ISUP_PARAM_GNI    0x2c   //Generic notification indicator ?
#define C_ISUP_PARAM_GN     0xc0   //Generic number     ?
#define C_ISUP_PARAM_HC     0x3d   //Hop counter              .......40
#define C_ISUP_PARAM_INFO   0x0f   //Information indicators
#define C_ISUP_PARAM_IRI    0x0e   //Information request indicators
#define C_ISUP_PARAM_LN     0x3f   //Location number ?
#define C_ISUP_PARAM_LPI    0x44   //Loop prevention indicators ?
#define C_ISUP_PARAM_MCIDQI 0x3b   //MCID request indicators  ?
#define C_ISUP_PARAM_MCIDRI 0x3c   //MCID response indicators  ?
#define C_ISUP_PARAM_MCI    0x38   //Message compatibility information  ?
#define C_ISUP_PARAM_MLPPP  0x3a   //MLPP precedence ?
#define C_ISUP_PARAM_NOCI   0x06   //Nature of connection indicators
#define C_ISUP_PARAM_NMC    0x5b   //Network management controls      ?     .....50
#define C_ISUP_PARAM_NSF    0x2f   //Network specific facility    ?
#define C_ISUP_PARAM_OBCI   0x29   //Optional backward call indicators  ?
#define C_ISUP_PARAM_OFCI   0x08   //Optional forward call indicators  ?
#define C_ISUP_PARAM_OCN    0x28   //Original called number             (15)  
#define C_ISUP_PARAM_OICP   0x2b   //Origination ISC point code      ?
#define C_ISUP_PARAM_PCI    0x39   //Parameter compatibility information ?
#define C_ISUP_PARAM_PDC    0x31   //Propagation delay counter
#define C_ISUP_PARAM_RAS    0x16   //Range and status
#define C_ISUP_PARAM_RCA    0x4e   //Redirect capability        ?
#define C_ISUP_PARAM_RC     0x77   //Redirect counter            ?       ......60
#define C_ISUP_PARAM_RGN    0x0b   //Redirecting number       ?
#define C_ISUP_PARAM_RI     0x13   //Redirection information   ?
#define C_ISUP_PARAM_RN     0x0c   //Redirection number         ?
#define C_ISUP_PARAM_RNR    0x40   //Redirection number restriction   ?
#define C_ISUP_PARAM_RO     0x32   //Remote operations           ?
#define C_ISUP_PARAM_SCFID  0x66   //SCF id         ?
#define C_ISUP_PARAM_SA     0x33   //Service activation      ?
#define C_ISUP_PARAM_SPC    0x1e   //Signalling point code       ?
#define C_ISUP_PARAM_SN     0x05   //Subsequent number
#define C_ISUP_PARAM_SRI    0x22   //Suspend/Resume indicators    ?         .....70
#define C_ISUP_PARAM_TNC    0x23   //Transit network selection     
#define C_ISUP_PARAM_TMR    0x02   //Transmission medium requirement    (must) (20)
#define C_ISUP_PARAM_TMRP   0x3e   //Transmission medium requirement prime ?
#define C_ISUP_PARAM_TMU    0x35   //Transmission medium used  ?
#define C_ISUP_PARAM_UIDAI  0x74   //UID action indicators    ?
#define C_ISUP_PARAM_UIDCI  0x75   //UID capability indicators   ?
#define C_ISUP_PARAM_USI    0x1d   //User service information      ?
#define C_ISUP_PARAM_USIP   0x30   //User service information prime   ?
#define C_ISUP_PARAM_UTI    0x34   //User teleservice information   ?
#define C_ISUP_PARAM_UTUI   0x2a   //User-to-user indicators                  ....80
#define C_ISUP_PARAM_UTUINF 0x20   //User-to-user information      (22)

