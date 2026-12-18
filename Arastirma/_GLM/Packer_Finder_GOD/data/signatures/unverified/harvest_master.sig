; ======================================================================
; THANOS v5.0 — HARVEST Master Signature DB (DEEP FULL-SWEEP)
; 70.866 depoluk DEEP listesinin tam süpürülmesinden hasat edildi
; Süpürme: 70866 depo (ok 67495, dead 103, toobig 0, empty 1, slow 0)
; Yeni imza: 1395 (YARA 743 + userdb 652) · Yeni belirteç: 534
; Üretim: tools/pipe/harvest_build.cpp (thanos_pipe harvest-build) — Python'sız
; Biçim: klasik PEiD userdb (T motoru + Ω HARVEST katmanı yükler)
; FP koruması: ≥8 bayt desen, ≥6 somut bayt, joker ≤%%60, aile kapısı
; ======================================================================

[.NET Reactor [SUSP_OBF_NET_Reactor_Native_Stub_Jan24]]
signature = C6 44 24 18 E0 C6 44 24 19 3B C6 44 24 1A 8D C6 44 24 1B 2A C6 44 24 1C A2 C6 44 24 1D 2A C6 44 24 1E 2A C6 44 24 1F 41 C6 44 24 20 D3 C6 44 24 21 20 C6 44 24 22 64 C6 44 24 23 06 C6 44 24 24 8A C6 44 24 25 F7 C6 44 24 26 3D C6 44 24 27 9D C6 44 24 28 D9 C6 44 24 29 EE C6 44 24 2A 15 C6 44 24 2B 68 C6 44 24 2C F4 C6 44 24 2D 76 C6 44 24 2E B9 C6 44 24 2F 34 C6 44 24 30 BF C6 44 24 31 1E C6 44 24 32 E7 C6 44 24 33 78 C6 44 24 34 98 C6 44 24 35 E9 C6 44 24 36 6F C6 44 24 37 B4
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[.NET Reactor [dotNET_Reactor]]
signature = 2E 4E 45 54 20 52 65 61 63 74 6F 72
ep_only = false
; src=Hackerchen716/smart-unpacker

[360 Jiagu [PWTHOR_Jiagu_Packer_Stub]]
signature = 61 73 73 65 74 73 2F 6C 69 62 6A 69 61 67 75 2E 73 6F
ep_only = false
; src=creedcybersec/PWTHOR-Threat-Advisory

[360 Jiagu [PWTHOR_Jiagu_Packer_Stub]]
signature = 61 73 73 65 74 73 2F 6C 69 62 6A 69 61 67 75 5F 36 34 2E 73 6F
ep_only = false
; src=creedcybersec/PWTHOR-Threat-Advisory

[360 Jiagu [PWTHOR_Jiagu_Packer_Stub]]
signature = 61 73 73 65 74 73 2F 6C 69 62 6A 69 61 67 75 5F 61 72 74 2E 73 6F
ep_only = false
; src=creedcybersec/PWTHOR-Threat-Advisory

[ACProtect (ACProtect 1.09g -> Risco software Inc)]
signature = 60F950E8010000007C58584950E8010000007E5858790466B9B872E8010000007A83C40485C8EB01EBC1F8BE72037301740F8101000000F9EB0175F9E80100
; src=nop-74/unpackers

[ACProtect (ACProtect 1.4x -> RISCO sof)]
signature = 47657450726F63416464726573730000004765744D6F64756C6548616E646C65410000004C6F61644C696272617279410000004578697450726F636573730000004D657373616765426F784100904D696E65496D706F72745F456E647373
ep_only = false
; src=nop-74/unpackers

[ACProtect (ACProtect V1.3X -> risc)]
signature = 6050E80100000075
; src=nop-74/unpackers

[ACProtect (ACProtect V1.4X -> risc)]
signature = 60E8010000007C83042406
; src=nop-74/unpackers

[ACProtect (ACProtect v1.35 -> risco software Inc. & Anticra)]
signature = 4B45524E454C33322E444C4C00????????????????????????????????????????5553455233322E444C4C00??????????????????????????????????????????????????????????????????0047657450726F63416464726573730000004765744D6F64756C6548616E646C65410000004C6F61644C696272617279410000004578697450726F636573730000004D657373616765426F784100904D696E65496D706F72745F456E6473
ep_only = false
; src=nop-74/unpackers

[ACProtect (ACProtect v1.90g -> Risco software Inc)]
signature = 600F87020000001BF8E8010000007383042406
; src=nop-74/unpackers

[APK (ANDpakk2 (apk2) V0.06 -> Dmitry "AND" Andreev * )]
signature = 60FCBE????????BF????????5783CDFF33C9F9EB05A402DB75058A1E4612DB72F433C04002DB75058A1E4612DB13C002DB75058A1E4612DB720E4802DB75058A1E4612DB13C0EBDC83E803720FC1E008AC83F0FF74
; src=nop-74/unpackers

[APK (ANDpakk2 (apk2) V0.18 -> Dmitry "AND" Andreev * )]
signature = FCBE????????BF????????5783CDFF33C9F9EB05A402DB75058A1E4612DB72F433C04002DB75058A1E4612DB13C002DB75058A1E4612DB720E4802DB75058A1E4612DB13C0EBDC83E803720FC1E008AC83F0FF744D
; src=nop-74/unpackers

[APK (u64 magic "APK Sig Block 42")]
signature = KEY.SIGN(SD_BYTES,PADDING.PKCS1V15(),HASHES.SHA256())
; src=Huai-Tian/Exuvia

[APK [Android_Suspicious_Permissions]]
signature = 61 6E 64 72 6F 69 64 2E 70 65 72 6D 69 73 73 69 6F 6E 2E 43 41 4D 45 52 41
ep_only = false
; src=Usman0220/apk-pipeline

[APK [Android_Suspicious_Permissions]]
signature = 61 6E 64 72 6F 69 64 2E 70 65 72 6D 69 73 73 69 6F 6E 2E 52 45 41 44 5F 43 4F 4E 54 41 43 54 53
ep_only = false
; src=Usman0220/apk-pipeline

[APK [Android_Suspicious_Permissions]]
signature = 61 6E 64 72 6F 69 64 2E 70 65 72 6D 69 73 73 69 6F 6E 2E 53 45 4E 44 5F 53 4D 53
ep_only = false
; src=Usman0220/apk-pipeline

[APK [BankingTrojan_Accessibility_Control]]
signature = 54 59 50 45 5F 56 49 45 57 5F 54 45 58 54 5F 53 45 4C 45 43 54 49 4F 4E 5F 43 48 41 4E 47 45 44
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_Accessibility_Control]]
signature = 61 6E 64 72 6F 69 64 2E 70 65 72 6D 69 73 73 69 6F 6E 2E 42 49 4E 44 5F 41 43 43 45 53 53 49 42 49 4C 49 54 59 5F 53 45 52 56 49 43 45
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_Accessibility_Control]]
signature = 67 65 74 54 65 78 74 28 29
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_C2_Communication]]
signature = 2E 66 69 72 65 62 61 73 65 69 6F 2E 63 6F 6D
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_C2_Communication]]
signature = 61 70 69 2E 74 65 6C 65 67 72 61 6D 2E 6F 72 67
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_C2_Communication]]
signature = 67 61 74 65 2E 70 68 70
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_Overlay_Abuse]]
signature = 4C 61 79 6F 75 74 49 6E 66 6C 61 74 65 72 2E 66 72 6F 6D
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_Overlay_Abuse]]
signature = 54 59 50 45 5F 41 50 50 4C 49 43 41 54 49 4F 4E 5F 4F 56 45 52 4C 41 59
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_Overlay_Abuse]]
signature = 61 6E 64 72 6F 69 64 2E 70 65 72 6D 69 73 73 69 6F 6E 2E 53 59 53 54 45 4D 5F 41 4C 45 52 54 5F 57 49 4E 44 4F 57
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_SMS_OTP_Theft]]
signature = 59 6F 75 72 20 4F 54 50 20 69 73
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_SMS_OTP_Theft]]
signature = 61 6E 64 72 6F 69 64 2E 70 65 72 6D 69 73 73 69 6F 6E 2E 52 45 41 44 5F 53 4D 53
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_SMS_OTP_Theft]]
signature = 61 6E 64 72 6F 69 64 2E 70 65 72 6D 69 73 73 69 6F 6E 2E 52 45 43 45 49 56 45 5F 53 4D 53
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_Targeted_Package_Monitoring]]
signature = 61 6E 64 72 6F 69 64 2E 69 6E 74 65 6E 74 2E 61 63 74 69 6F 6E 2E 50 41 43 4B 41 47 45 5F 41 44 44 45 44
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_Targeted_Package_Monitoring]]
signature = 61 6E 64 72 6F 69 64 2E 69 6E 74 65 6E 74 2E 61 63 74 69 6F 6E 2E 50 41 43 4B 41 47 45 5F 52 45 50 4C 41 43 45 44
ep_only = false
; src=goralm128/apk-inspector

[APK [BankingTrojan_Targeted_Package_Monitoring]]
signature = 63 6F 6D 2E 62 61 6E 6B 6F 66 61 6D 65 72 69 63 61 2E 61 6E 64 72 6F 69 64
ep_only = false
; src=goralm128/apk-inspector

[APK [MAL_RANSOM_Crime_DearCry_Mar2021_1]]
signature = 2F 72 65 61 64 6D 65 2E 74 78 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[APK [MAL_RANSOM_Crime_DearCry_Mar2021_1]]
signature = 44 45 41 52 43 52 59 21
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[APK [MAL_RANSOM_Crime_DearCry_Mar2021_1]]
signature = 63 72 65 61 74 65 20 72 73 61 20 65 72 72 6F 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[ASPack (ASPack 1.07b -> Solodovnikov Alexey)]
signature = 60E8000000005D81ED00B80003C52B850BDE898517DE0080BD01DE0000
; src=nop-74/unpackers

[ASPack (ASPack v1.00)]
signature = 60E8????????5D81ED921A44??B88C1A44??03C52B85CD1D44??8985D91D44??80BDC41D
; src=nop-74/unpackers

[ASPack (ASPack v1.01)]
signature = 60E8????????5D81EDD22A44??B8CC2A44??03C52B85A52E44??8985B12E44??80BD9C2E
; src=nop-74/unpackers

[ASPack (ASPack v1.02)]
signature = 60E8000000005D81ED96784300B89078430003
; src=nop-74/unpackers

[ASPack (ASPack v1.02)]
signature = 60E8????????5D81ED3ED943??B838??????03C52B850BDE43??898517DE43??80BD01DE43????7515FE8501DE43??E81D??????E87902????E81203????8B8503DE43??038517DE43??8944241C61
; src=nop-74/unpackers

[ASPack (ASPack v1.02)]
signature = 60E8????????5D81ED967843??B8907843??03C52B857D7C43??8985897C43??80BD747C
; src=nop-74/unpackers

[ASPack (ASPack v1.03)]
signature = 60E8????????5D81EDAE9843??B8A89843??03C52B85189D43??8985249D43??80BD0E9D
; src=nop-74/unpackers

[ASPack (ASPack v1.04)]
signature = 60E8????????5D81ED????????B8????????03C52B85??129D??89851E9D????80BD08
; src=nop-74/unpackers

[ASPack (ASPack v1.05)]
signature = 60E8????????5D81EDCE3A44??B8C83A44??03C52B85B53E44??8985C13E44??80BDAC3E
; src=nop-74/unpackers

[ASPack (ASPack v1.05)]
signature = 7500E9????????000000000000
; src=skylly3/CoolDumpper

[ASPack (ASPack v1.061)]
signature = 60E8????????5D81EDEAA843??B8E4A843??03C52B8578AD43??898584AD43??80BD6EAD
; src=nop-74/unpackers

[ASPack (ASPack v1.07)]
signature = 60E8????????5D81ED????????B8????????03C52B85??0BDE??898517DE????80BD01
; src=nop-74/unpackers

[ASPack (ASPack v1.08.)]
signature = 60EB035DFFE5E8F8FFFFFF81ED1B6A4400BB106A440003DD2B9D
; src=nop-74/unpackers

[ASPack (ASPack v1.08.0)]
signature = 60E8000000005D81ED0A4A4400BB044A440003
; src=nop-74/unpackers

[ASPack (ASPack v1.08.0)]
signature = 60E8000000005D81ED0A4A4400BB044A440003DD2B9DB150440083BDAC50440000899DBB
; src=nop-74/unpackers

[ASPack (ASPack v1.08.0)]
signature = 60EB0A5DEB02FF2545FFE5E8E9E8F1FFFFFFE981??????4400BB10??440003DD2B
; src=nop-74/unpackers

[ASPack (ASPack v1.08.0)]
signature = 60EB0A5DEB02FF2545FFE5E8E9E8F1FFFFFFE981??????44??BB10??44??03DD2B
; src=nop-74/unpackers

[ASPack (ASPack v1.08.0)]
signature = 60EB0A5DEB02FF2545FFE5E8E9E8F1FFFFFFE981ED236A4400BB10??440003DD2B9D
; src=nop-74/unpackers

[ASPack (ASPack v1.08.03)]
signature = 60EB035DFFE5E8F8FFFFFF81ED1B6A4400BB106A440003DD
; src=salmanmallah/packerscope

[ASPack (ASPack v2.)]
signature = 60E872050000EB3387DB90
; src=nop-74/unpackers

[ASPack (ASPack v2.1)]
signature = 60E803000000E9EB045D4555C3E8
; src=nop-74/unpackers

[ASPack (ASPack v2.1)]
signature = 60E803000000E9EB045D4555C3E801000000EB5DBBEDFFFFFF03DD81
; src=nop-74/unpackers

[ASPack (ASPack v2.11)]
signature = 60E802000000EB095D
; src=nop-74/unpackers

[ASPack (ASPack v2.11)]
signature = 60E802000000EB095D5581ED39394400
; src=salmanmallah/packerscope

[ASPack (ASPack v2.11)]
signature = 60E802000000EB095D5581ED39394400C3E93D0400
; src=nop-74/unpackers

[ASPack (ASPack v2.11)]
signature = 60E802000000EB095D5581ED39394400C3E9590400
; src=nop-74/unpackers

[ASPack (ASPack v2.12b)]
signature = 60E803000000E9EB045D4555C3E801000000EB5D
; src=salmanmallah/packerscope

[ASPack (ASPack v2.24)]
signature = 60E870050000EB33
; src=salmanmallah/packerscope

[ASPack (ASPack v2.x)]
signature = A8030000617508B801000000C20C006800000000C38B85260400008D8D3B0400005150FF
; src=nop-74/unpackers

[ASPack (ASPack v2.x)]
signature = A803????617508B801??????C20C??68????????C38B852604????8D8D3B04????5150FF
; src=nop-74/unpackers

[ASPack (ASPack v?.?)]
signature = 7500E9????????00000000
ep_only = false
; src=nop-74/unpackers

[ASPack (Aspack Scrambler v0.1 -> kungbim * Signed by Sol)]
signature = 9CE803000000E9EB045D4555C3E801000000EB5DBBEDFFFFFF03DD81EB00??????83BD2204000000899D220400000F85650300008D852E04000050FF954D0F00
; src=nop-74/unpackers

[ASPack (Aspack Scrambler v0.1 -> kungbim * Signed by Sol)]
signature = 9CE872050000EB??????????????????????????????????????00000000000000000000
; src=nop-74/unpackers

[ASPack [ASPack_Chinese]]
signature = 3B 20 20 46 6F 72 20 62 65 67 69 6E 6E 69 6E 67 20 6F 66 20 74 72 61 6E 73 6C 61 74 65 20 2D 20 63 6F 70 79 20 65 6E 67 6C 69 73 68 2E 69 6E 69 20 69 6E 74 6F 20 74 68 65 20 79 6F 75 72 6C 61 6E 67 75 61 67 65 2E 69 6E 69
ep_only = false
; src=PinDemonium/PinDemonium

[ASPack [ASPack_Chinese]]
signature = 3B 20 20 50 6C 65 61 73 65 2C 20 74 72 61 6E 73 6C 61 74 65 20 74 65 78 74 20 6F 6E 6C 79 20 61 66 74 65 72 20 73 69 6D 62 6F 6C 20 27 3D 27
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[ASPack [ASPack_Chinese]]
signature = 3D 20 43 6C 69 63 6B 20 68 65 72 65 20 69 66 20 79 6F 75 20 77 61 6E 74 20 74 6F 20 67 65 74 20 79 6F 75 72 20 72 65 67 69 73 74 65 72 65 64 20 63 6F 70 79 20 6F 66 20 41 53 50 61 63 6B
ep_only = false
; src=PinDemonium/PinDemonium

[ASPack [ASPack_Chinese]]
signature = 3D 20 43 6F 6D 70 72 65 73 73 20 77 69 74 68 20 41 53 50 61 63 6B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[ASPack [ASPack_Chinese]]
signature = 45 2D 4D 61 69 6C 3A 20 20 20 20 20 20 20 20 20 20 20 20 20 20 20 20 20 20 20 20 20 20 73 68 69 6E 6C 61 6E 40 6B 6D 31 36 39 2E 6E 65 74
ep_only = false
; src=PinDemonium/PinDemonium

[ASPack [ASPack_v212]]
signature = 60 E8 00 00 00 00 58 20 C0 79
ep_only = false
; src=Hackerchen716/smart-unpacker

[ASPack [sig_238_cmd_2]]
signature = 3C 25 40 20 70 61 67 65 20 69 6D 70 6F 72 74 3D 22 6A 61 76 61 2E 69 6F 2E 2A 22 20 25 3E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[ASPack [sig_238_cmd_2]]
signature = 49 6E 70 75 74 53 74 72 65 61 6D 20 69 6E 20 3D 20 63 68 69 6C 64 2E 67 65 74 49 6E 70 75 74 53 74 72 65 61 6D 28 29 3B
ep_only = false
; src=PinDemonium/PinDemonium

[ASPack [sig_238_cmd_2]]
signature = 50 72 6F 63 65 73 73 20 63 68 69 6C 64 20 3D 20 52 75 6E 74 69 6D 65 2E 67 65 74 52 75 6E 74 69 6D 65 28 29 2E 65 78 65 63 28
ep_only = false
; src=PinDemonium/PinDemonium

[ASPack [sig_238_cmd_2]]
signature = 52 61 6E 67 65 53 63 61 6E 2E 45 58 45
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[ASPack [sig_238_cmd_2]]
signature = 53 74 72 69 6E 67 20 63 6D 64 20 3D 20 72 65 71 75 65 73 74 2E 67 65 74 50 61 72 61 6D 65 74 65 72 28 22
ep_only = false
; src=PinDemonium/PinDemonium

[ASPack [sig_238_cmd_2]]
signature = 77 68 69 6C 65 20 28 28 63 20 3D 20 69 6E 2E 72 65 61 64 28 29 29 20 21 3D 20 2D 31 29 20 7B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[ASProtect (ASProtect 1.33 - 2.1 Registered -> Alexey Solodo)]
signature = 6801??????E801000000C3
; src=nop-74/unpackers

[ASProtect (ASProtect 2.3 ske 4.26[3])]
signature = 6801604300E801000000C3C31780CF57
; src=skylly3/CoolDumpper

[ASProtect (ASProtect 2.3 ske 5.14[2])]
signature = 6801A04100E801000000C3C30B36CF
; src=skylly3/CoolDumpper

[ASProtect (ASProtect 2.3 ske 6.26)]
signature = 6801C08200680B104000C3C3
ep_only = false
; src=skylly3/CoolDumpper

[ASProtect (ASProtect SKE 2.1x (dll) -> Alexey Solodovnikov )]
signature = 60E803000000E9EB045D4555C3E801000000EB5DBBEDFFFFFF03DD81EB00??????807D4D01750C8B74242883FE01895D4E75318D45535053FFB5ED0900008D453550E9820000000000000000000000000000000000000000000000000000000100000000B8F8C0A523505003454E5B85C0741CEB01E881FBF8C0A523743533D2566A0056FF754EFFD05E83FE00752433D28B454185C074075252FF7535FFD08B453585C0740D68008000006A00FF7535FF553D5B0BDB6175066A0158C20C0033C0F7D81BC040C20C
; src=nop-74/unpackers

[ASProtect (ASProtect v1.)]
signature = 60E801??????905D81ED????????BB????????03DD2B
; src=nop-74/unpackers

[ASProtect (ASProtect v1.1 MT)]
signature = 60E9????????9178797979
; src=nop-74/unpackers

[ASProtect (ASProtect v1.2 -> Alexey Solodovnikov (h1))]
signature = 9060E81B000000E9FC8DB50F0600008BFEB997000000AD3578563412AB4975F6EB045D4555C3E9
ep_only = false
; src=nop-74/unpackers

[ASProtect (ASProtect v1.23 RC)]
signature = 6801????00E801000000C3
; src=nop-74/unpackers

[ASProtect (ASProtect v1.23 RC4 build 08.07 (dll) -> Alexey )]
signature = 60E803000000E9EB045D4555C3E801000000EB5DBBEDFFFFFF03DD81EB00??????807D4D01750C8B74242883FE01895D4E75318D45535053FFB5D50900008D453550E9820000000000000000000000000000000000000000000000000000000100000000B8F8C0A523505003454E5B85C0741CEB01E881FBF8C0A523743533D2566A0056FF754EFFD05E83FE00752433D28B454185C074075252FF7535FFD08B453585C0740D68008000006A00FF7535FF553D5B0BDB6175066A0158C20C0033C0F7D81BC040C20C
; src=nop-74/unpackers

[ASProtect (ASProtect v1.23 RC4 build 08.07 (exe) -> Alexey )]
signature = 9060E803000000E9EB045D4555C3E801000000EB5DBBEDFFFFFF03DD81EB????????807D4D01750C8B74242883FE01895D4E75318D45535053FFB5D50900008D453550E9820000000000000000000000000000000000000000000000000000000000000000B8F8C0A523505003454E5B85C0741CEB01E881FBF8C0A523743533D2566A0056FF754EFFD05E83FE00752433D28B454185C074075252FF7535FFD08B453585C0740D68008000006A00FF7535FF553D5B0BDB6175066A0158C20C0033C0F7D81BC040C20C
ep_only = false
; src=nop-74/unpackers

[ASProtect (ASProtect v?.? -> If you know this version, post)]
signature = 9060E803000000E9EB045D4555C3E801000000EB5DBBEDFFFFFF03DD81EB00????00807D4D01750C8B74242883FE01895D4E75318D45535053FFB5DD0900008D453550E982000000000000000000000000000000000000000000000000000000000000
ep_only = false
; src=nop-74/unpackers

[ASProtect (Hide PE 1.0--1.1 Asprotect-> BGCorp  sign by lin)]
signature = 68????????E8????0000C3C3
; src=skylly3/CoolDumpper

[Allatori [MAL_JAVA_Loader_Final_Jar_Aug25]]
signature = 47 65 74 43 70 75 2E 63 6C 61 73 73 50 4B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Allatori [MAL_JAVA_Loader_Final_Jar_Aug25]]
signature = 4D 41 4E 49 46 45 53 54 2E 4D 46 4D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Allatori [MAL_JAVA_Loader_Final_Jar_Aug25]]
signature = 4F 62 66 75 73 63 61 74 69 6F 6E 20 62 79 20 41 6C 6C 61 74 6F 72 69 20 4F 62 66 75 73 63 61 74 6F 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Armadillo (Armadillo 4.30a -> Silicon Realms Toolworks (h))]
signature = 4464654461746120696E697469616C697A65642028414E5349292C2061707020737472696E677320617265202725732720616E6420272573270000004464654461746120696E697469616C697A65642028554E49434F4445292C2061707020737472696E677320617265202725532720616E64202725532700000000507574537472696E6728272573272900476574537472696E6728292C2066616C73650000476574
ep_only = false
; src=nop-74/unpackers

[Armadillo (Armadillo 4.40 (Public Build))]
signature = 60E8000000005D50510FCAF7D29CF7D20FCAEB0F
; src=skylly3/CoolDumpper

[Armadillo (Armadillo 4.40 -> Silicon Realms Toolworks (h))]
signature = 312E312E34000000C2E094BE93FCDEC6B62483F7D2A492774027CFEBD86F50B4B52924FA45080452D51BD28C8A1E6EFF8C5F4289F183B127C56957FC550ADD44BE2A02976B6515AA31E9287D491BDFB55D08A8BAA873DCF6D105425553797374656D0000530079007300740065006D00000000004444452050726F63657373696E67000053775044444500004400440045002000500072006F00630065007300730069006E00670000000000530077005000440044004500000000003C0000
ep_only = false
; src=nop-74/unpackers

[Armadillo (Armadillo 4.44a public build -> Silicon Realms T)]
signature = 558BEC83EC0C5356578B450850FF15????????83C4048945FC8B45FC51B900080000B906000000F7D10FC8F7D14141414141414183C1044141414183C1034141414141414941FEC1FEC1FEC183C10DFEC1FEC1FEC1
; src=nop-74/unpackers

[Armadillo (Armadillo V6.X Dll -> Silicon Realms Toolworks *)]
signature = 00000000000000000000000020000060????????????????????????????????00D00000????????00000000000000000000000020000060????????????????????????????????00600100????????0000000000
ep_only = false
; src=nop-74/unpackers

[Armadillo (Armadillo V6.X Minimum Protection -> Silicon Rea)]
signature = E8????????E9????????6A0C68????????E8????????8365E4008B75083B35????????77226A04E8????????598365FC0056E8????????598945E4C745FCFEFFFFFFE8????????8B45E4E8????????C36A04E8
; src=nop-74/unpackers

[Armadillo (Armadillo v1.60)]
signature = 558BEC6AFF689871400068482D400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.7)]
signature = 558BEC6AFF68????????68????????64
; src=nop-74/unpackers

[Armadillo (Armadillo v1.7)]
signature = 558BEC6AFF68B0714000686C37400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.72 - v1.7)]
signature = 558BEC6AFF68E8C1????68F486????64A1????????50648925????????83EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.8)]
signature = 558BEC6AFF68E0C14000686484400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.8)]
signature = 558BEC6AFF68E0C14000687481400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.8)]
signature = 558BEC6AFF68E8C1000068F486000064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.8)]
signature = 558BEC6AFF68E8C1400068F486400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.9)]
signature = 558BEC6AFF6810F2400068649A400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.9)]
signature = 558BEC6AFF6898??????6810??????64A1????????50648925????????83EC585356578965E8FF
; src=nop-74/unpackers

[Armadillo (Armadillo v1.90)]
signature = 558BEC64FF6810F2400068149B400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.90)]
signature = 558BEC6AFF6810F2400068749D400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.90b)]
signature = 558BEC6AFF6808E24000689495400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.90b)]
signature = 558BEC6AFF6808E2400068B496400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.90b)]
signature = 558BEC6AFF68E0C14000680489400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.90b)]
signature = 558BEC6AFF68F0C1400068A489400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v1.xx - v2.x)]
signature = 558BEC538B5D08568B750C578B7D1085
; src=nop-74/unpackers

[Armadillo (Armadillo v2.0)]
signature = 558BEC6AFF680002410068C4A0400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v2.0)]
signature = 558BEC6AFF680802410068049A400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v2.00b2-2.00b)]
signature = 558BEC6AFF6800F2400068C4A0400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v2.10b)]
signature = 558BEC6AFF68181241006824A0400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v2.2)]
signature = 558BEC6AFF681012410068F4A0400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v2.20b)]
signature = 558BEC6AFF683012410068A4A5400064A100000000506489250000000083EC
; src=nop-74/unpackers

[Armadillo (Armadillo v2.5)]
signature = 558BEC6AFF6840??????6854??????64A1????????50648925????????83EC585356578965E8FF1558??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.5)]
signature = 558BEC6AFF68????????40????????685464A100000000506489250000000083EC585356578965E8FF??????155833D28AD4
; src=nop-74/unpackers

[Armadillo (Armadillo v2.5)]
signature = 558BEC6AFF68????????E0????????68D464A100000000506489250000000083EC585356578965E8FF??????15
; src=nop-74/unpackers

[Armadillo (Armadillo v2.5)]
signature = 558BEC6AFF68B8??????68D0??????64A1????????50648925????????83EC585356578965E8FF15
; src=nop-74/unpackers

[Armadillo (Armadillo v2.5)]
signature = 558BEC6AFF68B8??????68F8??????64A100000000506489250000000083EC585356578965E8FF1520??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.5)]
signature = 558BEC6AFF68E0??????68D4??????64A1????????50648925????????83EC585356578965E8FF15
; src=nop-74/unpackers

[Armadillo (Armadillo v2.50b)]
signature = 558BEC6AFF68B8??????68F8??????64A1????????50648925????????83EC585356578965E8FF1520??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.52 beta)]
signature = 558BEC6AFF68????????B0????????686064A100000000506489250000000083EC585356578965E8FF??????15
; src=nop-74/unpackers

[Armadillo (Armadillo v2.52b)]
signature = 558BEC6AFF68B0??????6860??????64A1????????50648925????????83EC585356578965E8FF15
; src=nop-74/unpackers

[Armadillo (Armadillo v2.53b)]
signature = 558BEC6AFF68D8??????6814??????64A1????????50648925????????83EC585356578965E8FF
; src=nop-74/unpackers

[Armadillo (Armadillo v2.5x - v2.6)]
signature = 558BEC6AFF68????????68????????64A100000000506489250000000083EC585356578965E8FF1558??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.6)]
signature = 558BEC6AFF6828??????68E4??????64A1????????50648925????????83EC585356578965E8FF156C??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.6)]
signature = 558BEC6AFF68D0??????6834??????64A1????????50648925????????83EC585356578965E8FF1568??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.60)]
signature = 558BEC6AFF6840??????68F4??????64A1????????50648925????????83EC585356578965E8FF156C??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.60)]
signature = 558BEC6AFF68????????6894??????64A1????????50648925????????83EC585356578965E8FF156C??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.60b)]
signature = 558BEC6AFF6850??????6874??????64A1????????50648925????????83EC585356578965E8FF1558??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.60b)]
signature = 558BEC6AFF6890??????6824??????64A1????????50648925????????83EC585356578965E8FF1560??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.65b)]
signature = 558BEC6AFF6838??????6840??????64A1????????50648925????????83EC585356578965E8FF1528??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.75)]
signature = 558BEC6AFF6868??????68D0??????64A1????????50648925????????83EC585356578965E8FF1528??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.8)]
signature = 558BEC6AFF6868??????68????????64A1????????50648925????????83EC585356578965E8FF1528??????33D28AD48915
; src=nop-74/unpackers

[Armadillo (Armadillo v2.xx (CopyMem II))]
signature = 6A??8BB5????????C1E6048B85????????2507????8079054883C8F84033C98A88????????8B95????????81E207????8079054A83CAF84233C08A
; src=nop-74/unpackers

[Armadillo (Armadillo v3.0)]
signature = 60E8????????5D5051EB0FB9EB0FB8EB07B9EB0F90EB08FDEB0BF2EBF5EBF6F2EB08FDEBE9F3EBE4FCE959586033
; src=nop-74/unpackers

[Armadillo (Armadillo v3.00)]
signature = 60E8????????5D5051EB0FB9EB0FB8EB07B9EB0F90EB08FDEB0BF2EBF5EBF6F2EB08FDEBE9F3EBE4FCE959585051
; src=nop-74/unpackers

[Armadillo (Armadillo v3.01, v3.0)]
signature = 60E8000000005D5051EB0FB9EB0FB8EB07B9EB0F90EB08FDEB0BF2EBF5EBF6F2EB08FDEBE9F3EBE4FCE959585051EB0FB9EB0FB8EB07B9EB0F90EB08FDEB0BF2EBF5EBF6F2EB08FDEBE9F3EBE4FCE959585051EB0FB9EB0FB8EB07B9EB0F90EB08FDEB0BF2EBF5EBF6F2EB08FDEBE9F3EBE4FCE959586033C97502EB15EB33C975187A0C700EEB0DE8720E79F1FF1500790974F0EB87DB7AF0A033615051EB0FB9EB0FB8EB07B9EB0F90EB08FDEB0BF2EBF5EBF6F2EB08FDEBE9F3EBE4FCE95958609C33C0E809000000E8E8230000007A23A08B0424EB037A29E9C60090C3E870F087D27107E900408BDB7A11EB08E9EBF7EBC3E87AE970DA7BD171F3E9
; src=nop-74/unpackers

[Armadillo (Armadillo v3.1)]
signature = 558BEC6AFF68E09744006820C0420064A100000000506489250000000083EC585356578965E8FF154C41440033D28AD4891590A144008BC881E1FF000000890D8CA14400C1E10803CA890D88A14400C1E810A384A1440033F656E8721600005985C075086A1CE8B0000000598975FCE83D130000FF1530404400A384B74400E8FB110000A3E0A14400E8A40F0000E8E60E0000E84EF6FFFF8975D08D45A450FF1538404400E8770E000089459CF645D00174060FB745D4EB036A0A5850FF759C5656FF157C41440050E849D4FEFF8945A050E83CF6FFFF8B45EC8B088B09894D985051E8B50C00005959C38B65E8FF7598E82EF6FFFF833DE8A144000175
; src=nop-74/unpackers

[Armadillo (Armadillo v3.x)]
signature = 60E8????????5D5051EB0FB9EB0FB8EB07B9EB0F90EB08FDEB0BF2EBF5EBF6F2EB08FDEBE9F3EBE4FCE959
; src=nop-74/unpackers

[Armadillo (Armadillo v4.x - v5.x)]
signature = 60E8000000005D5051EB0FB9EB0FB8EB07B9EB0F90EB08FDEB0BF2EBF5EBF6
; src=salmanmallah/packerscope

[Armadillo [Armadillo_packed]]
signature = 60 E8 00 00 00 00 5D 50 51 EB 0F B9 EB 0F B8 EB 07
ep_only = false
; src=salmanmallah/packerscope

[Armadillo [Armadillo_v9x]]
signature = 53 69 6C 69 63 6F 6E 20 52 65 61 6C 6D 73
ep_only = false
; src=Hackerchen716/smart-unpacker

[AutoIt [AutoIt]]
signature = 41 75 74 6F 49 74 20 45 72 72 6F 72
ep_only = false
; src=horsicq/Detect-It-Easy

[AutoIt [AutoIt]]
signature = 4D 69 73 73 69 6E 67 20 6F 70 65 72 61 74 6F 72 20 69 6E 20 65 78 70 72 65 73 73 69 6F 6E 2E
ep_only = false
; src=horsicq/Detect-It-Easy

[AutoIt [AutoIt]]
signature = 4D 69 73 73 69 6E 67 20 72 69 67 68 74 20 62 72 61 63 6B 65 74 20 27 29 27 20 69 6E 20 65 78 70 72 65 73 73 69 6F 6E 2E
ep_only = false
; src=horsicq/Detect-It-Easy

[AutoIt [AutoIt_2]]
signature = 54 68 69 73 20 69 73 20 61 20 63 6F 6D 70 69 6C 65 64 20 41 75 74 6F 49 74 20 73 63 72 69 70 74 2E 20 41 56 20 72 65 73 65 61 72 63 68 65 72 73 20 70 6C 65 61 73 65 20 65 6D 61 69 6C 20 61 76 73 75 70 70 6F 72 74 40 61 75 74 6F 69 74 73 63 72 69 70 74 2E 63 6F 6D 20 66 6F 72 20 73 75 70 70 6F 72 74 2E
ep_only = false
; src=horsicq/Detect-It-Easy

[AutoIt [MALWARE_Multi_Exaramel]]
signature = 76 65 6E 64 6F 72 2F 67 6F 6C 61 6E 67 5F 6F 72 67 2F 78 2F 63 72 79 70 74 6F 2F
ep_only = false
; src=horsicq/Detect-It-Easy

[AutoIt [MALWARE_Multi_Exaramel]]
signature = 76 65 6E 64 6F 72 2F 67 6F 6C 61 6E 67 5F 6F 72 67 2F 78 2F 6E 65 74 2F 68 74 74 70 32
ep_only = false
; src=horsicq/Detect-It-Easy

[AutoIt [MALWARE_Multi_Exaramel]]
signature = 76 65 6E 64 6F 72 2F 67 6F 6C 61 6E 67 5F 6F 72 67 2F 78 2F 74 65 78 74 2F 75 6E 69 63 6F 64 65
ep_only = false
; src=horsicq/Detect-It-Easy

[AutoIt [Suspicious_AutoIt_by_Microsoft]]
signature = 4D 69 63 72 6F 73 6F 66 74 20 43 6F 72 70 6F 72 61 74 69 6F 6E 2E 20 41 6C 6C 20 72 69 67 68 74 73 20 72 65 73 65 72 76 65 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [CN_Honker_Baidu_Extractor_Ver1_0]]
signature = 5C 55 73 65 72 73 5C 41 64 6D 69 6E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [CN_Honker_Baidu_Extractor_Ver1_0]]
signature = 62 61 69 64 75 2E 63 6F 6D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [CN_Honker_Baidu_Extractor_Ver1_0]]
signature = 73 6F 73 6F 2E 63 6F 6D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [CN_Honker_GetWebShell]]
signature = 65 63 68 6F 20 50 2E 4F 70 65 6E 20 22 47 45 54 22 2C 22 68 74 74 70 3A 2F 2F 77 77 77 2E 62 61 69 64 75 2E 63 6F 6D 2F 6D 61 2E 65 78 65 22 2C 30 20 3E 3E 72 75 6E 2E 76 62 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [CN_Honker_GetWebShell]]
signature = 68 74 74 70 3A 2F 2F 31 32 37 2E 30 2E 30 2E 31 2F 73 71 6C 2E 61 73 70 3F 69 64 3D 31
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [CN_Honker_GetWebShell]]
signature = 6E 65 74 20 75 73 65 72 20 61 64 6D 69 6E 24 20 68 61 63 6B 20 2F 61 64 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [CN_Honker_Webshell_PHP_php5]]
signature = 50 72 6F 63 65 73 73 20 70 3D 52 75 6E 74 69 6D 65 2E 67 65 74 52 75 6E 74 69 6D 65 28 29 2E 65 78 65 63 28 22 63 6D 64 20 2F 63 20 22 2B 73 74 72 43 6D 64 29 3B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [CN_Honker_Webshell_PHP_php5]]
signature = 65 63 68 6F 20 73 72 28 33 35 2C 69 6E 28 27 68 69 64 64 65 6E 27 2C 27 64 69 72 27 2C 30 2C 24 64 69 72 29 2E 69 6E 28 27 68 69 64 64 65 6E 27 2C 27 63 6D 64 27 2C 30 2C 27 6D 79 73 71 6C 5F 64 75 6D 70 27 29 2E 22 3C 62 3E 22 2E 24
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [CN_Honker_Webshell_PHP_php5]]
signature = 65 6C 73 65 20 69 66 28 69 73 73 65 74 28 24 5F 50 4F 53 54 5B 27 72 65 76 65 72 73 65 27 5D 29 29 20 7B 20 69 66 28 40 66 74 70 5F 6C 6F 67 69 6E 28 24 63 6F 6E 6E 65 63 74 69 6F 6E 2C 24 75 73 65 72 2C 73 74 72 72 65 76 28 24 75 73 65 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [IronPanda_Malware4]]
signature = 3C 61 20 68 72 65 66 3D 27 68 74 74 70 3A 2F 2F 77 77 77 2E 62 61 69 64 75 2E 63 6F 6D 27 3E 61 61 73 64 3C 2F 61 3E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [IronPanda_Malware4]]
signature = 54 65 73 74 50 6C 75 67 69 6E 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [IronPanda_Malware4]]
signature = 5A 63 67 2E 54 65 73 74 2E 41 73 70 78 53 70 79 50 6C 75 67 69 6E 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [OracleScan]]
signature = 4D 59 42 4C 4F 47 3A 48 54 54 50 3A 2F 2F 48 49 2E 42 41 49 44 55 2E 43 4F 4D 2F 30 58 32 34 51
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [OracleScan]]
signature = 55 53 45 52 5F 4E 41 4D 45
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [OracleScan]]
signature = 5C 42 6F 72 6C 61 6E 64 5C 44 65 6C 70 68 69 5C 52 54 4C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [PassCV_Sabre_Malware_1]]
signature = 46 3A 5C 45 78 63 61 6C 69 62 75 72 5C 45 78 63 61 6C 69 62 75 72 5C 45 78 63 61 6C 69 62 75 72 5C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [PassCV_Sabre_Malware_1]]
signature = 62 69 6E 5C 6F 53 61 62 65 72 53 76 63 2E 70 64 62
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Baidu [PassCV_Sabre_Malware_1]]
signature = 63 6D 64 2E 65 78 65 20 2F 63 20 4D 44 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[CodeVeil (CodeVeil V1.2-V1.3 -> XHEO * Sign.By.fly * 20080)]
signature = 0000000000000000000000000000000000000000000000000000??????????????????????????8D642400558BEC5356578B4D108381B80000000583A1C0000000DF33C05F5E5BC9C38BFF60E801000000B85EE801
ep_only = false
; src=nop-74/unpackers

[ConfuserEx [ConfuserEx_AntiDebug_Safe]]
signature = 67 65 74 5F 49 73 41 74 74 61 63 68 65 64
ep_only = false
; src=bronxc/confuserex-detector

[ConfuserEx [ConfuserEx_AntiDump]]
signature = 08 1F 3C D3 58 0D 08 09 4B 58 0D
ep_only = false
; src=bronxc/confuserex-detector

[ConfuserEx [ConfuserEx_AntiDump]]
signature = 11 06 1A D3 18 5A 58 20 ?? ?? ?? ?? 53
ep_only = false
; src=bronxc/confuserex-detector

[ConfuserEx [ConfuserEx_AntiDump]]
signature = 11 1A 20 ?? ?? ?? ?? 5A 20 ?? ?? ?? ?? 61
ep_only = false
; src=bronxc/confuserex-detector

[ConfuserEx [ConfuserEx_ControlFlow_Switch]]
signature = 20 ?? ?? ?? ?? 61 25 0A ?? 5E 45
ep_only = false
; src=bronxc/confuserex-detector

[ConfuserEx [ConfuserEx_General]]
signature = E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 8? ?? E2 80 AE
ep_only = false
; src=bronxc/confuserex-detector

[ConfuserEx [ConfuserEx_InvalidMetadata]]
signature = 23 53 74 72 69 6E 67 73
ep_only = false
; src=bronxc/confuserex-detector

[ConfuserEx [ConfuserEx_Resources_Protection]]
signature = 67 65 74 5F 43 75 72 72 65 6E 74 44 6F 6D 61 69 6E
ep_only = false
; src=bronxc/confuserex-detector

[ConfuserEx [ConfuserEx_Watermark]]
signature = 43 6F 6E 66 75 73 65 72 2E 43 6F 72 65
ep_only = false
; src=bronxc/confuserex-detector

[ConfuserEx [EternalRocks_svchost]]
signature = 43 6F 6E 66 75 73 65 72 45 78 20 76
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[ConfuserEx [EternalRocks_svchost]]
signature = 73 76 63 68 6F 73 74 2E 74 61 73 6B 68 6F 73 74 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[ConfuserEx [HKTL_NET_GUID_neo_ConfuserEx]]
signature = 65 39 38 34 39 30 62 62 2D 36 33 65 35 2D 34 39 32 64 2D 62 31 34 65 2D 33 30 34 64 65 39 32 38 66 38 31 61
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[ConfuserEx [Obfuscation_Tool_Signatures]]
signature = 42 61 62 65 6C 20 4F 62 66 75 73 63 61 74 6F 72
ep_only = false
; src=sjkim1127/Reversecore_MCP

[ConfuserEx [SUSP_OBF_NET_ConfuserEx_Name_Pattern_Jan24]]
signature = 5F 43 6F 72 ?? ?? ?? 4D 61 69 6E
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[ConfuserEx [SUSP_OBF_NET_ConfuserEx_Name_Pattern_Jan24]]
signature = 6D 73 63 6F 72 65 65 2E 64 6C 6C
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[DEX [fake_chrome_updater_dex_android]]
signature = 41 54 77 76 58 68 67 30 4A 44 59 4E 57 7A 51 36 59 56 6B 59 4A 79 45 6F 44 56 63 37 64 44 39 43 54 53 64 30 49 6B 68 4F 50 44 63 6A 41 77 3D 3D
ep_only = false
; src=gemesa/threat-detection-rules

[DEX [fake_chrome_updater_dex_android]]
signature = 47 54 73 68 53 6C 30 6E 64 43 46 43 54 48 55 2F 4C 30 46 55 4D 44 42 6F 44 57 6F 77 4A 7A 4A 4D 53 69 45 39 4B 45 6F 57
ep_only = false
; src=gemesa/threat-detection-rules

[Devirtualized [binaryshield]]
signature = 41 57 41 56 41 55 41 54 41 53 41 52 41 51 41 50 55 57 56 52 51 53 50 9c 49 89 e7 48 81 ec 00 01 00 00 65 4c 8b 34 25 60 00 00 00 4d 8b 76 10 4c 89 b4 24 88 00 00 00 45 8b af 80 00 00 00 4d 01 f5 41 8b 45 00 49 83 c5 04 4c 01 f0 ff e0
ep_only = false
; src=xlatbx59/Bshld

[Devirtualized [binaryshield]]
signature = 4c 89 fc 9d 58 5b 59 5a 5e 5f 5d 41 58 41 59 41 5a 41 5b 41 5c 41 5d 41 5e 41 5f c3
ep_only = false
; src=xlatbx59/Bshld

[Devirtualized [binaryshield]]
signature = 4d 8b 3f 48 8d b4 24 97 00 00 00 49 39 f7 7f 22 48 89 e7 49 39 ff 49 0f 42 ff 48 83 ef 40 48 83 ee 08 48 c7 c1 90 00 00 00 fd f3 a4 48 ff c7 48 89 fc 41 8b 45 00 49 83 c5 04 4c 01 f0 ff e0
ep_only = false
; src=xlatbx59/Bshld

[Dotfuscator [dotfuscator]]
signature = 4F 62 66 75 73 63 61 74 65 64 20 77 69 74 68 20 44 6F 74 66 75 73 63 61 74 6F 72
ep_only = false
; src=horsicq/Detect-It-Easy

[EXECryptor (EXECryptor 2.1.17 -> Strongbit/SoftComplete Deve)]
signature = BE????????B80000????8945FC89C28B460C09C00F84??00000001D089C350FF1594??????09C00F850F00000053FF1598??????09C00F84??0000008945F86A008F45F48B0609C08B55FC0F85030000008B461001D00345F48B188B7E1001D7037DF409DB0F84??000000F7C3000000800F85040000008D5C130281E3FFFFFF7F53FF75F8FF159C??????09C00F84??00000089078345F404E9A6FFFF
ep_only = false
; src=nop-74/unpackers

[EXECryptor (EXECryptor 2.2.4 -> Strongbit/SoftComplete Devel)]
signature = 6B65726E656C33322E646C6C0000000000004765744D6F64756C6548616E646C6541000000004C6F61644C696272617279410000000047657450726F63416464726573730000000000004578697450726F6365737300000000005669727475616C416C6C6F63000000005669727475616C46726565000000????????????????????????????????????????????????????????????????????????????????????????????????000000007573657233322E646C6C000000004D657373616765426F7841000000????????????????00000000????????????????????????????????000000000000000000000000000000000000000000000000000000
ep_only = false
; src=nop-74/unpackers

[EXECryptor (EXECryptor 2.2.4 -> Strongbit/SoftComplete Devel)]
signature = E8F7FEFFFF05????0000FFE0E8EBFEFFFF05????0000FFE0E804000000FFFFFFFF5E
; src=nop-74/unpackers

[EXECryptor (EXECryptor 2.2.4 -> Strongbit/SoftComplete Devel)]
signature = E8F7FEFFFF05????0000FFE0E8EBFEFFFF05????0000FFE0E8??0000
; src=nop-74/unpackers

[EXECryptor (EXECryptor 2.x -> SoftComplete Developemen)]
signature = A4????0000000000FFFFFFFF3C????0094????00D8????0000000000FFFFFF
ep_only = false
; src=nop-74/unpackers

[EXECryptor (EXECryptor V2.1X -> SoftComplete.co)]
signature = E9????????669C60508D88????????8D900416????8BDC8B
; src=nop-74/unpackers

[EXECryptor (EXECryptor V2.1X -> softcomplete.co)]
signature = 83C6148B55FCE9??FFFF
ep_only = false
; src=nop-74/unpackers

[EXECryptor (EXECryptor V2.2X -> softcomplete.co)]
signature = FFE0E804000000FFFFFFFF5EC3
ep_only = false
; src=nop-74/unpackers

[EXECryptor (EXECryptor v1.3.0.4)]
signature = E8240000008B4C240CC70117000100C781??????????????31C089411489411880
; src=nop-74/unpackers

[EXECryptor (EXECryptor v1.3.0.4)]
signature = E824??????8B4C240CC70117??01??C781??????????????31C089411489411880
; src=nop-74/unpackers

[EXECryptor (EXECryptor v1.4.0.)]
signature = E8240000008B4C240CC70117000100C781B800000000????0031C0894114894118
; src=nop-74/unpackers

[EXECryptor (EXECryptor v1.5.1.)]
signature = E824??????8B4C240CC70117??01??C781B8??????????????31C089411489411880A1C1??????FEC331C064FF30648920CC
; src=nop-74/unpackers

[EXECryptor (EXECryptor vx.x.x.)]
signature = E824??????8B4C240CC70117??01??C781B8??????????????31C089
; src=nop-74/unpackers

[EXECryptor (ExeCryptor 2.3x *)]
signature = E8F7FEFFFF054AC00000FFE0E8EBFEFFFF05681F0000FFE0E804000000FFFFFFFF5EC30000000000000000000000000000000000000000000000000000000000
; src=nop-74/unpackers

[Enigma Protector (ENIGMA Protector V1.1-> Sukhov Vladimi)]
signature = 60E8000000005D83
; src=nop-74/unpackers

[Enigma Protector (ENIGMA Protector V1.12-> Sukhov Vladimi)]
signature = 60E8000000005D83C5FA81ED??????00??????????????????????????????????????????????????????????????E8010000009A83C404EB02FF3560E8240000000000FFEB02CD208B44240C8380B80000000331C0C383C008EB02FF1589C461EB2EEAEB2B83042403EB010031C0EB018564FF30
; src=nop-74/unpackers

[Enigma Protector (ENIGMA Protector V1.X-> Sukhov Vladimi)]
signature = 456E69676D612070726F746563746F722076
ep_only = false
; src=nop-74/unpackers

[Enigma Protector (Enigma Protector V1.33 Build 20070810 -> Sukhov )]
signature = 558BEC83C4F0B800104000E8010000009A83C4108BE55DE9??????00
; src=nop-74/unpackers

[Enigma Protector (Enigma Protector v1.x)]
signature = 60E8000000005D83ED0680BD????????01
; src=salmanmallah/packerscope

[Enigma Protector (Enigma protector 1.10 (unregistered))]
signature = 6072807288728C729072947298729C72A072A459A8B05CE839D539E439F131F95C3D58CA5F56B12D207A2E301632722B72361CA533A99CAD9CB19CB59CB99CBD9CC19CC59CC99CCD9CD19CD59CD99CDD9CE19CE589E9510BC480BC7E350937E7C93DC945C94D7492BAE4E9246BDF3E0E380C4910278051A18E3AA3C8AE3B1C
ep_only = false
; src=nop-74/unpackers

[Enigma Protector (Enigma protector 1.11 - 1.14 - 1.16 * sign by sk)]
signature = 558BEC6AFF68????????68????????64A100000000506489250000000083C4??E801000000??83C4048BE55DE9
; src=skylly3/CoolDumpper

[Enigma Protector (Enigma protector 1.1x - 1.3x * sign by skylly)]
signature = 558BEC83C4F0B800104000E8????????9A83C4108BE55DE9
; src=skylly3/CoolDumpper

[Enigma Protector (Enigma protector v1.02 -> Vladimir Sukhov (h))]
signature = 60E8000000005D83ED0681ED??????????????????????????????????????????????????????????????????????E8010000009A83C404EB02FF3560E8240000000000FFEB02CD208B44240C8380B80000000331C0C383C008EB02FF1589C461EB2EEAEB2B83042403EB010031C0EB018564FF30EB0183648920EB02CD2089009A648F0500000000EB02C1905861EB013EBE01000000C1E60283EC0487DE891C
ep_only = false
; src=nop-74/unpackers

[Enigma Protector [APT6_Malware_Sample_Gen]]
signature = 36 33 36 43 37 33 36 39 36 34 33 41 34 36 33 33 34 34 33 30 34 34 33 33 33 36 34 36 32 44 33 32 33 33 34 36 33 38 32 44 33 34 33 36 33 38 33 32 32 44 34 31 33 31 33 39 33 35 32 44 33 37 33 34 34 33 33 39 33 32 34 32 33 30 33 33 34 34 33 34 34 31 34 36
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Enigma Protector [APT6_Malware_Sample_Gen]]
signature = 4D 6F 7A 69 6C 6C 61 2F 35 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 39 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 31 3B 20 57 4F 57 36 34 3B 20 54 72 69 64 65 6E 74 2F 35 2E 30 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Enigma Protector [APT6_Malware_Sample_Gen]]
signature = 53 50 43 4B 21 69 74 20 69 73 20 61 20 5B 28 3F 72 69 64 64 6C 65 3F 29 20 77 72 61 70 70 65 64 20 69 6E 20 61 20 7B 6D 79 73 74 65 72 79 7D 5D 20 69 6E 73 69 64 65 20 61 6E 20 3C 65 6E 69 67 6D 61 3E 21
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Enigma Protector [CN_Honker_PHP_php11]]
signature = 3C 74 72 3E 3C 74 64 3E 3C 62 3E 3C 3F 70 68 70 20 69 66 20 28 21 24 77 69 6E 29 20 7B 65 63 68 6F 20 77 6F 72 64 77 72 61 70 28 6D 79 73 68 65 6C 6C 65 78 65 63 28 27 69 64 27 29 2C 39 30 2C 27 3C 62 72 3E 27 2C 31 29 3B 7D 20 65 6C 73 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Enigma Protector [CN_Honker_PHP_php11]]
signature = 65 63 68 6F 20 27 5B 63 50 61 6E 65 6C 20 46 6F 75 6E 64 5D 20 27 2E 24 6C 6F 67 69 6E 2E 27 3A 27 2E 24 70 61 73 73 2E 22 20 20 53 75 63 63 65 73 73 5C 6E 22 3B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Enigma Protector [CN_Honker_PHP_php11]]
signature = 66 6F 72 65 61 63 68 20 28 67 6C 6F 62 28 24 5F 47 45 54 5B 27 70 61 74 68 74 6F 6D 61 73 73 27 5D 2E 22 2F 2A 2E 68 74 6D 22 29 20 61 73 20 24 69 6E 6A 65 63 74 6A 30 30 29 20 7B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Enigma Protector [EnigmaPacker_Rare]]
signature = 50 2E 72 65 6C 24 6F 63 24
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Enigma Protector [Enigma_Protected_Malware]]
signature = 52 d9 47 5d 5d 5d dd a6 b4 52 d9 4c 5d 5d 5d 3b
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Enigma Protector [Enigma_Protected_Malware]]
signature = 5d 5d 5d aa bf 5e 95 d6 dc 51 5d 5d 5d 5e 98 0d
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Enigma Protector [Enigma_Protected_Malware]]
signature = 9f 59 14 52 d8 a9 a2 a2 a2 00 9f 51 5d d6 d1 79
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Enigma Protector [Enigma_Protected_Malware_May17_RhxFiles]]
signature = 7c 7c c5 7d 7c 7c 7c 7e ae 73 f9 79 7c 7c 7c f6
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Enigma Protector [Enigma_Protected_Malware_May17_RhxFiles]]
signature = 82 62 6b 6b 6b 68 a5 ea aa 69 6b 6b 6b 3a 3b 94
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Enigma Protector [Enigma_Protected_Malware_May17_RhxFiles]]
signature = bd 9c 74 f6 7a 3a f7 94 c5 7d 7c 7c 7c 7e ae 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[FSG (FSG 1.31 -> dulek/x)]
signature = BE??????00BF??????00BB??????0053BB??????00B2
; src=nop-74/unpackers

[FSG (FSG 2.0)]
signature = 87257CE10401619455A4B680FF1373F933C9FF13731633C0FF13731FB68041B010FF1312C073FA753AAAEBE0FF530802F683D901750EFF5304EB24ACD1E8742D
; src=skylly3/CoolDumpper

[FSG (FSG V1.33 -> dulek/xt)]
signature = 55E80000000033C033C933D25D648B1A8DBD00FF
; src=nop-74/unpackers

[FSG (FSG v1.)]
signature = 4B45524E454C33322E646C6C00004C6F61644C69627261727941000047657450726F634164647265737300??00000000
; src=nop-74/unpackers

[FSG (FSG v1.)]
signature = BBD0014000BF00104000BE????????53E80A00000002D275058A164612D2C3B280A46A025BFF142473F733C9FF1424731833C0FF14247321B30241B010FF142412C073F9753FAAEBDCE8430000002BCB7510E838000000EB28ACD1E8744113C9EB1C9148C1E008ACE8220000003D007D0000730A80FC05730683F87F77024141958BC5B301568BF72BF0F3A45EEB9633C941FF54240413C9FF54240472F4C35F5B0FB73B4F74084F7413C1E70CEB078B7B025783C3044343E952FFFFFF5FBB????????478B37AF57FF139533C0AE75FDFE0F74EF
; src=nop-74/unpackers

[FSG (FSG v1.)]
signature = BBD0014000BF00104000BE????????53E80A00000002D275058A164612D2C3FCB280A46A02
; src=nop-74/unpackers

[FSG (FSG v1.)]
signature = BBD00140??BF??1040??BE????????FCB2808A064688074702D275058A
; src=nop-74/unpackers

[FSG (FSG v1.0)]
signature = BBD0014000BF00104000BE????????53E80A000000
; src=salmanmallah/packerscope

[FSG (FSG v1.00 (Eng) -> dulek/x)]
signature = BBD0014000BF00104000BE??????0053E80A00000002D275058A164612D2C3FCB280A46A025BFF142473F733C9FF1424731833C0FF14247321B30241B010FF142412C073F9753FAAEBDCE8430000002BCB7510E838000000EB28ACD1E8744113C9EB1C9148C1E008ACE8220000003D007D0000730A80FC05730683F87F77024141958BC5B301568BF72BF0F3A45EEB9633C941FF54240413C9FF54240472F4C35F5B0FB73B4F74084F7413C1E70CEB078B7B025783C3044343E951FFFFFF5FBB28????00478B37AF57FF139533C0AE75FDFE0F74EFFE0F750647FF37AFEB09FE0F0F84??????FF5755FF53040906AD75DB8BECC31C????00000000000000
; src=nop-74/unpackers

[FSG (FSG v1.10  -> dulek/xt -> (Borland Delphi / Borl)]
signature = 2BC2E802000000954A598D3D52F12AE8C1C81CBE2E????18EB02ABA003F7EB02CD2068F40000000BC75B03CB8A068A16E8020000008D4659EB01A402D3EB02CD2002D3E80200000057AB5881C2AA87ACB90FBEC980EA0FE801000000645902D3EB02D65C8816EB02CD2046E8020000006BB5594B0FB7C60BDB75B1EB0250AA91445C90D295579BAEE1A465??????B309A1C6BFC2C5CA9D43D65EED20EFB2A698691FCA96A8FAFA122577F3DD60F273A8C3452E2243C4FA152E7397BED50425A6D5E0FC54ECD9A084C404FAD6D7073A144F18F6ABD888B8E7CBC436B8514E4B97297CB43FD799BC66DACE9CACDD010D656DCDF55EF68E7F364FA7AF27C7705
; src=neoz/peid-rs

[FSG (FSG v1.10 (Eng) -> bart/x)]
signature = BBD0014000BF00104000BE??????0053E80A00000002D275058A164612D2C3B280A46A025BFF142473F733C9FF1424731833C0FF14247321B30241B010FF142412C073F9753FAAEBDCE8430000002BCB7510E838000000EB28ACD1E8744113C9EB1C9148C1E008ACE8220000003D007D0000730A80FC05730683F87F77024141958BC5B301568BF72BF0F3A45EEB9633C941FF54240413C9FF54240472F4C35F5B0FB73B4F74084F7413C1E70CEB078B7B025783C3044343E952FFFFFF5FBB27????00478B37AF57FF139533C0AE75FDFE0774EFFE07750647FF37AFEB09FE070F841A????FF5755FF53040906AD75DB8BECC31B????0000000000000000
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> bart/xt -> (Watcom C/C++ EXE))]
signature = EB02CD2003??8D??80????00??????????????????EB
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> bart/xt -> WinRAR-SF)]
signature = 80E9A1C1C11368E4167546C1C1055EEB019D6864863746EB028CE05FF7
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> bart/xt -> WinRAR-SF)]
signature = EB0102EB02CD20B880??4200EB0155BEF400000013DF13D80FB638D1F3
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> bart/xt -> WinRAR-SFX)]
signature = EB0102EB02CD20B880??4200EB0155BEF400000013
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/x)]
signature = BBD00140??BF??1040
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/x)]
signature = E801000000????E8??0000
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland C++ 1999)]
signature = EB02CD202BC86880????00EB021EBB5EEB02CD2068B12B6E37405B0FB6
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland C++))]
signature = 23CAEB025A0DE8020000006A3558C1C910BE80????000FB6C9EB02CD20
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland C++))]
signature = 23CAEB025A0DE8020000006A3558C1C910BE80????000FB6C9EB02CD20BBF4000000EB0204FAEB01FAEB015FEB02CD208A16EB02113180E931EB023011C1E91180EA04EB02F0EA33CB81EAABAB190804D503C280EA330FB6C90FBE0E8816EB015FEB016B46EB016D0FBEC04BEB02CD200FBEC92BC93BD975B0EB0199C1C105919DB2E322E2A1E2F222E2A0??????E235CAECE2E2E2E4B457E76CF828F4B4A5946215BD8695E4E1F60655DA15ABE1F60655FA15A2E1F606550395E42392F2E1F606F4A255DB57218CCDBECA25E2E2E20DAD57F2CA1AE2E2E2CD0A8EB3CA5623F5ABCDFE732AA3C2EA8ECA04E2E2E21FE25FE2E255EC62DEE755E865DA6159
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland Delphi /)]
signature = 1BDBE8020000001A0D5B6880????00E801000000EA5A58EB02CD2068F4
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland Delphi /)]
signature = 1BDBE8020000001A0D5B6880????00E801000000EA5A58EB02CD2068F4000000EB02CD205E0FB6D080CA5C8B38EB0135EB02DC9781EFF7651743E80200000097CB5B81C7B28BA10C8BD183EF17EB020C6583EF4313D683C732F7DA03FEEB02CD2087FA8810EB02CD2040E802000000F1F85B4E2BD285F675AFEB02DE09EB01EF344A7CBC7D3D7F90C18241??????87DB71948B8C8D906105961CA9DAA7685A4A19CD764050A09EB4C5159BD76EA5BBCC1CC2DE6CACC2D323D265B5F565C6B6CCDDCC7B2FB633FE6AAC9EAB07C5C6C7F3943FDBB405CECFD0BCFA7FA5BD4A18EBA2C5F76D259FBFE88DCA05E4E5E624E866EAEB5FF76EEBF564F876EC746D
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland Delphi /)]
signature = 2BC2E802000000954A598D3D52F12AE8C1C81CBE2E????18EB02ABA003
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland Delphi /)]
signature = 2BC2E802000000954A598D3D52F12AE8C1C81CBE2E????18EB02ABA003F7EB02CD2068F40000000BC75B03CB8A068A16E8020000008D4659EB01A402D3EB02CD2002D3E80200000057AB5881C2AA87ACB90FBEC980EA0FE801000000645902D3EB02D65C8816EB02CD2046E8020000006BB5594B0FB7C60BDB75B1EB0250AA91445C90D295579BAEE1A465??????B309A1C6BFC2C5CA9D43D65EED20EFB2A698691FCA96A8FAFA122577
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland Delphi /)]
signature = 2BC2E802000000954A598D3D52F12AE8C1C81CBE2E????18EB02ABA003F7EB02CD2068F40000000BC75B03CB8A068A16E8020000008D4659EB01A402D3EB02CD2002D3E80200000057AB5881C2AA87ACB90FBEC980EA0FE801000000645902D3EB02D65C8816EB02CD2046E8020000006BB5594B0FB7C60BDB75B1EB0250AA91445C90D295579BAEE1A465??????B309A1C6BFC2C5CA9D43D65EED20EFB2A698691FCA96A8FAFA122577F3DD60F273A8C3452E2243C4FA152E7397BED50425A6D5E0FC54ECD9A084C404FAD6D7073A144F18F6ABD888B8E7CBC436B8514E4B97297CB43FD799BC66DACE9CACDD010D656DCDF55EF68E7F364FA7AF27C770
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland Delphi /)]
signature = 2BC2E802000000954A598D3D52F12AE8C1C81CBE2E????18EB02ABA003F7EB02CD2068F40000000BC75B03CB8A068A16E8020000008D4659EB01A402D3EB02CD2002D3E80200000057AB5881C2AA87ACB90FBEC980EA0FE801000000645902D3EB02D65C8816EB02CD2046E8020000006BB5594B0FB7C60BDB75B1EB0250AA91445C90D295579BAEE1A465??????B309A1C6BFC2C5CA9D43D65EED20EFB2A698691FCA96A8FAFA122577FF3DD60F273A8C3452E2243C4FA152E7397BED50425A6D5E0FC54ECD9A084C404FAD6D7073A144F18F6ABD888B8E7CBC436B8514E4B97297CB43FD799BC66DACE9CACDD010D656DCDF55EF68E7F364FA7AF27C77
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland Delphi /)]
signature = C1C810EB010FBF03746677C1E91D6883????77EB02CD205EEB02CD202B
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland Delphi /)]
signature = EB012EEB02A555BB80????0087FE8D05AACEE063EB0175BA5ECEE063EB
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland Delphi /)]
signature = EB02CD20EB02CD20EB02CD20C1E618BB80????00EB0282B8EB01108D05
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Borland Delphi 2)]
signature = EB0156E802000000B2D9596880??4100E8020000006532595EEB02CD20
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (MASM32 / TASM32 )]
signature = F7D80FBEC2BE80????000FBEC9BF083B6507EB02D829BBECC59AF8EB01
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (MASM32 / TASM32))]
signature = 03F723FE33FBEB02CD20BB80??4000EB0186EB0190B8F400000083EE05
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (MASM32 / TASM32))]
signature = 03F723FE33FBEB02CD20BB80??4000EB0186EB0190B8F400000083EE052BF281F6EE000000EB02CD208A0BE802000000A9545EC1EE07F7D7EB01DE81E9B796A0C4EB016BEB02CD2080E94BC1CF08EB017180E91CEB02F049C1F609880BF7DE0FB6F243EB02CD20C1E70A48EB0189C1E7142BFF3BC775A8E801000000815FF7D7D9EE1F5E1EDD1E2E5E1EDC????5E1E7106281E1E1E20F09323A8346430F0E1D09E51F9C2D1201D3242911651E71D3242913651DE1D3242913FD1205FCE2E1D324230DE9117935DC809FA06611E1E1E49E9932E06561E1E1E0946CAEF06925F31E7093AAF66DFFE26CA06401E1E1E5B1E9B1E1E91289E1A239124A1169D95
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (MASM32))]
signature = EB01DBE80200000086435E8D1DD075CF83C1EE1D6850??8F83EB023D0F
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = 03DEEB01F8B880??4200EB02CD206817A0B3ABEB01E8590FB6DB680BA1B3ABEB02CD205E80CBAA2BF1EB02CD20430FBE3813D680C3472BFEEB01F403FEEB024F4E81EF93537C3C80C32981F78A8F678B80C3C72BFEEB02CD2057EB02CD205A8810EB02CD2040E802000000C5625A4EE801000000435A2BDB3BF375B1C1F30D92B8DC0C4E0DB7F70A39F4B5????36FF45D9FAFBFEFDFECD6BFE820D28F3B6A6A0711FBA929CEEDAFE0D47DB09AEDFE3F650E4129EC8ECFB4DEA77C90375E0D2D6E5E28B41B641FA70B0A0ABF9B5C0BFED7825CB96E5A8A7AAA0DC5F739D14F0B56A87B73BE56D77B2458CB99695A0DCA21E9C9B119308839BF89E0A8E10F7
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = 0BD08BDAE80200000040A05AEB019DB880????00EB02CD2003D38D35F4000000EB0135EB018880CA7C80F3748B38EB02ACBA03DBE801000000A55BC1C20B81C7DA100A4EEB01082BD183EF14EB02CD2033D383EF27EB028253EB02CD2087FA881080F3CAEB02CD204003D70BD04E1BD2EB02CD202BD23BF275ACF7DA80C3AF911C3162A161206171A1611F??????61B4496B6161616333D666EB77A773332413E1943C051463607585D459942A607585D4799421607585D4821463A211716075857321D45AD6A00B4C3D49A46161618C2CD67149996161614C890D3249D5A2742A4C7DF2A92241690D49836161619E61DE6161D46BE15D66D467E459E0D8
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = 0BD08BDAE80200000040A05AEB019DB880??????EB02CD2003D38D35F4
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = 2C711BCAEB012AEB01658D3580????0080C98480C968BBF4000000EB01
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = 33D20FBED2EB01C7EB01D88D0580??????EB02CD20EB01F8BEF4000000
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = 87FEE80200000098CC5FBB80????00EB02CD2068F4000000E801000000
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = 91EB02CD20BF50BC046F91BED0????6FEB02CD202BF7EB02F0468D1DF4
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = C1CB10EB010FB90374F6EE0FB6D38D0583????EF80F3F62BC1EB01DE68
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = C1CE10C1F60F6800????002BFA5B23F98D1580????00E801000000B65E
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = D1E903C06880????00EB02CD205E40BBF400000033CA2BC70FB616EB01
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = E8010000000E59E8010000005858BE80????00EB0261E968F4000000C1
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = E8010000005A5EE802000000BADD5E03F2EB0164BB80????008BFAEB01
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = EB014D83F64C6880????00EB02CD205BEB012368481C2B3AE802000000
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = EB019D0BDE03D7EB02????8D05????????EB0279??C1CB0868????????EB02????0BDA5E
; src=skylly3/CoolDumpper

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = EB0209940FB7FF6880????0081F68E0000005BEB0211C28D05F4000000
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = EB02AB35EB02B5C68D0580????00C1C211BEF4000000F7DBF7DB0FBE38
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = EB02CD20??CF????80????00
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = F7D0EB02CD20BEBB741CFBEB02CD20BF3B????FBC1C10333F7EB02CD20
; src=nop-74/unpackers

[FSG (FSG v1.10 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = F7D84049EB02E00A8D3580??????0FB6C2EB019C8D1DF4000000EB013C
; src=nop-74/unpackers

[FSG (FSG v1.20 (Eng) -> dulek/xt -> (Borland C++))]
signature = C1F007EB02CD20BE80????001BC68D1DF40000000FB606EB02CD208A160FB6C3E801000000DC5980EA37EB02CD202AD3EB02CD2080EA731BCF32D3C1C80E80EA230FB6C902D3EB01B502D3EB02DB5B81C2F6567BF6EB02567B2AD3E801000000ED58881613C346EB02CD204BEB02CD202BC93BD975A1E802000000D76B58EB009E966A2867AB6954033E7F??????310D634435383718879F108C37C641804C5E8BDB604C3A280830BF9305D158132DB886AEC85816A695C59403336FFF922098879CE5B920B568DE164A15C17F7271653EA98520AF5A59542666E93F27DE8E7D345361F7AF09295CF73683605F52925CD05655C9617AFDEF7EE870F86E7B
; src=nop-74/unpackers

[FSG (FSG v1.20 (Eng) -> dulek/xt -> (Borland Delphi /)]
signature = 0FB6D0E8010000000C5AB880????00EB0200DE8D35F4000000F7D2EB020EEA8B38EB01A0C1F31181EF8488F44CEB02CD2083F72287D333FEC1C31983F726E802000000BCDE5A81EFF7EF6F18EB02CD2083EF7FEB01F72BFEEB017F81EFDF30901EEB02CD2087FA881080EA0340EB01204EEB013D83FE0075A2EB02CD20EB01C3787342F7356C2D3FED3397??????5DF0452955575571630272E91F2D67B1C091FD1058A390716C8311E05D20AE5C7183D07B1097541711C00E00337685333C332131F550CE566C89C8F7CD70D5E3DD08E84E25FF0DF3EDEFC80B89A6CD7742F0A6C819663DB2CDE789CB13D7D5E31EDF5AE3D550DFB33932C02DB03FB4B4
; src=nop-74/unpackers

[FSG (FSG v1.20 (Eng) -> dulek/xt -> (Borland Delphi /)]
signature = 0FBEC1EB010E8D35C3BEB622F7D16843????22EB02B5155FC1F11533F780E9F9BBF4000000EB028FD0EB0208AD8A162BC71BC780C27A4180EA10EB013C81EACFAEF1AAEB01EC81EABBC6ABEE2CE332D30BCB81EAABEE90142C772AD3EB01872AD3E80100000092598816EB02520846EB02CD204B80F1C285DB75AEC1E004EB00DAB2825C9BC789984F8AF7??????B14DDFB8ADACABD40727D450CF9AD51CECF2277718404EA4A8B4CB9F1DD9EC1FADBC82AAC04C0AA21545188FBB0793BEC0BCA3B09D51D4F1082262966D09737E71A53AE57D94A396999872B231577BFAAE9D284F99EFA325496003428B54535E9250D4524DC15576FDF78AFC780C8287
; src=nop-74/unpackers

[FSG (FSG v1.20 (Eng) -> dulek/xt -> (MASM32 / TASM32))]
signature = 33C22CFB8D3D7E45B480E8020000008A45586802??8C7FEB02CD205E80C91603F7EB0240B068F400000080F12C5BC1E9050FB6C98A160FB6C90FBFC72AD3E802000000994C5880EA53C1C9162AD3E8020000009DCE5880EA33C1E11232D34880C226EB02CD208816F7D846EB01C04B408D0D000000003BD975B7EB0114EB010ACFC5935390DA9667548DCC????518E18745382838047B4D241FB64316AAF7D89BC0A91D78337394350A232DC81323A4B973DD9631F5542F04532609A2851614B384B12E449C4990947F9428C48514E70CFB8122B780906071755D6EA108D3F28E5020EA258B8D60FA8E510EBE8F123EF61E5E254EAA92A22AF17A123979A
; src=nop-74/unpackers

[FSG (FSG v1.20 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = C1E006EB02CD20EB0127EB0124BE80??420049EB01998D1DF4000000EB015CF7D81BCAEB01318A1680E941EB01C2C1E00AEB01A181EAA88C18A13446E801000000625932D3C1C902EB016880F21A0FBEC9F7D12AD3EB0242C0EB0108881680F19880C9284691EB02C0554BEB015534440BDB75ADE8010000009D590BC6EB016CE9D2C382C203C2B282C200????7CC26FDABCC2C2C2CC1C3DCF4CD884D00CFDF042770D66F1ACC1DECE97BAD7EBC3AEDE91AAD5020D1EEE3F2377C4017212C10E1E148237AB390188C9DECA07C2C2C2177949B2DA0AC2C2C2A9EA6E91AA2E03CF7B9FCE51FA6DA2AA568AE4C2C2C207C247C2C217B842C68D318845BA3D2B
; src=nop-74/unpackers

[FSG (FSG v1.20 (Eng) -> dulek/xt -> (Microsoft Visual)]
signature = EB02CD20EB01918D3580????0033C26883937E7D0CA45B23C36877937E7DEB01FA5FE802000000F7FB5833DFEB013FE8020000001188580FB616EB02CD20EB02862F2AD3EB02CD2080EA2FEB015232D380E9CD80EA738BCF81C29644EB04EB02CD208816E80200000044A25946E801000000AD594B80C11383FB0075B2F7D9968F804D0C4C91501C0C508A??????50E93416504C4C0E7E9B49C632023E7E7B5E8CC56B503F0E0F38C89518D165112CB88728C34C0B3CACD92D154E8F1C404F28983E10C145DB8F063FEC48614C505081DFC320348410100C1F68DCFF248C4D29F51D2CBF74CFF024C0082E0C0C10510C9110108116D0544BD742C354CBC9
; src=nop-74/unpackers

[FSG (FSG v1.3)]
signature = BBD0014000BF00104000BE????????53BB????????B280A4B680FFD373F933
; src=nop-74/unpackers

[FSG (FSG v1.3)]
signature = BEA4014000AD93AD97AD5696B280A4B680FF13
; src=nop-74/unpackers

[FSG (FSG v1.30 (Eng) -> dulek/x)]
signature = BBD0014000BF00104000BE??????0053E80A00000002D275058A164612D2C3B280A46A025BFF142473F733C9FF1424731833C0FF14247321B30241B010FF142412C073F9753FAAEBDCE8430000002BCB7510E838000000EB28ACD1E8744113C9EB1C9148C1E008ACE8220000003D007D0000730A80FC05730683F87F77024141958BC5B301568BF72BF0F3A45EEB9633C941FF54240413C9FF54240472F4C35F5B0FB73B4F74084F7413C1E70CEB078B7B025783C3044343E952FFFFFF5FBB??????00478B37AF57FF139533C0AE75FDFE0F74EFFE0F750647FF37AFEB09FE0F0F84??????FF5755FF53040906AD75DB8BECC3??????0000000000000000
; src=nop-74/unpackers

[FSG (FSG v1.31 (Eng) -> dulek/x)]
signature = BBD0014000BF00104000BE??????0053BB??????00B280A4B680FFD373F933C9FFD3731633C0FFD37323B68041B010FFD312C073FA7542AAEBE0E84600000002F683D9017510E838000000EB28ACD1E8744813C9EB1C9148C1E008ACE8220000003D007D0000730A80FC05730683F87F77024141958BC5B600568BF72BF0F3A45EEB9733C941FFD313C9FFD372F8C302D275058A164612D2C35B5B0FB73B4F74084F7413C1E70CEB078B7B025783C3044343E958FFFFFF5FBB??????00478B37AF57FF139533C0AE75FDFE0F74EFFE0F750647FF37AFEB09FE0F0F84??????FF5755FF53048906AD85C075D98BECC3??????000000000000000000880100
; src=nop-74/unpackers

[FSG (FSG v1.33 (Eng) -> dulek/x)]
signature = BEA4014000AD93AD97AD5696B280A4B680FF1373F933C9FF13731633C0
; src=nop-74/unpackers

[FSG (FSG v1.33 (Eng) -> dulek/x)]
signature = BEA4014000AD93AD97AD5696B280A4B680FF1373F933C9FF13731633C0FF13731FB68041B010FF1312C073FA753CAAEBE0FF530802F683D901750EFF5304EB26ACD1E8742F13C9EB1A9148C1E008ACFF53043D007D0000730A80FC05730683F87F77024141958BC5B600568BF72BF0F3A45EEB9D8BD65EAD48740A7902AD50568BF297EB87AD935E46AD9756FF1395AC84C075FBFE0E74F0790546AD50EB09FE0E0F84??????FF5655FF5304ABEBE033C941FF1313C9FF1372F8C302D275058A164612D2C3??????00000000000000000054010000??????000000000000000000000000000000000000000000610100006F010000000000000000000000
; src=nop-74/unpackers

[FSG (FSG v1.33)]
signature = BE????????AD93AD97AD5696B280
; src=salmanmallah/packerscope

[FSG (FSG v2.0 -> bart/x)]
signature = 8725??????00619455A4B680FF
; src=nop-74/unpackers

[FSG (FSG v2.0 -> bart/xt)]
signature = 8725??????00619455A4B6??FF13
; src=skylly3/CoolDumpper

[FSG [FSG_packed]]
signature = BB D0 01 40 00 BF 00 10 40 00 BE ?? ?? ?? ?? 53
ep_only = false
; src=salmanmallah/packerscope

[FSG [FSG_v20]]
signature = 87 25 ?? ?? ?? ?? 61 94 55 A4 B6 80
ep_only = false
; src=Hackerchen716/smart-unpacker

[FSG [fsg]]
signature = 01 00 4E 33 01 10 02 00 00 60 01 00 00 04 00 00 00 32 01 00 00 00 00 00 00 00 00 00 00 00 00 00 40 00 00 40
ep_only = false
; src=jeffli678/unipacker

[FSG [fsg]]
signature = 87 25 ?? ?? ?? ?? 61 94 55 A4 B6 80 FF 13
ep_only = false
; src=jeffli678/unipacker

[Hermes [Hermes2_1]]
signature = 53 59 53 54 45 4D 5C 43 75 72 72 65 6E 74 43 6F 6E 74 72 6F 6C 53 65 74 5C 43 6F 6E 74 72 6F 6C 5C 4E 6C 73 5C 4C 61 6E 67 75 61 67 65 5C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Hermes [Hermes2_1]]
signature = 66 69 6E 69 73 68 20 77 6F 72 6B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Hermes [Hermes2_1]]
signature = 74 65 73 74 6C 69 62 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Inno Setup (Inno Setup Modul)]
signature = 496E6E6F53657475704C647257696E646F7700005354415449
; src=nop-74/unpackers

[Inno Setup (Inno Setup Module -> JRSoftware)]
signature = 558BEC83C4B853565733C08945F08945BC8945B8E8????FFFFE8??85FFFFE8??A7FFFFE8??A7FFFFE8??A8FFFFE8????FFFF
; src=nop-74/unpackers

[Inno Setup (Inno Setup Module 5.x1)]
signature = 558BEC83C4CC53565733C08945F08945DCE8FA97FFFFE801AAFFFFE82CCCFFFFE873CCFFFFE80AF3FFFFE871F4FFFF33C05568769F400064FF3064892033D255
; src=nop-74/unpackers

[Inno Setup (Inno Setup Module 5.xx)]
signature = 558BEC83C4CC53565733C08945F08945DCE8D698FFFFE8DDAAFFFFE800CDFFFFE847CDFFFFE83EF3FFFFE8A5F4FFFF33C055689A9E400064FF3064892033D255
; src=nop-74/unpackers

[Inno Setup (Inno Setup Module v1.09)]
signature = 558BEC83C4C053565733C08945F08945C48945C0E8A77FFFFFE8FA92FFFFE8F1B3FFFF33
; src=nop-74/unpackers

[Inno Setup (Inno Setup Module v1.2.)]
signature = 558BEC83C4C053565733C08945F08945EC8945C0E85B73FFFFE8D687FFFFE8C5A9FFFFE8
; src=nop-74/unpackers

[Inno Setup (Inno Setup Module v5.xx)]
signature = 558BEC83C4A453565733C08945C48945C08945A48945D08945C88945CC8945D48945D88945ECB8C4BE4000E81488FFFF33C0556881C6400064FF3064892033D2
; src=nop-74/unpackers

[Inno Setup (Inno Setup Module v5.xx)]
signature = 558BEC83C4C453565733C08945F08945DCE86E96FFFFE875A8FFFFE8A0CAFFFFE8E7CAFFFFE80EF3FFFFE875F4FFFF33C055680BA1400064FF3064892033D255
; src=nop-74/unpackers

[Inno Setup (Inno Setup V5.X -> Jordan Russell   * Sign.By.fl)]
signature = 0000000000000000496E6E6F205365747570204D657373616765732028352E????????????00000000000000000000000000000000000000000000000000000000000000000000000000000000000000??8C4000303132333435363738394142434445464748494A4B4C4D4E4F50515253545556008D4000????????????????????????????????????????00000000
ep_only = false
; src=skylly3/CoolDumpper

[Inno Setup [APT10_Malware_Sample_Gen]]
signature = 30 30 32 35 36 32 30 36 36 35 35 39 36 38 31 2E 72 33 75 38 2E 63 6F 6D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Inno Setup [APT10_Malware_Sample_Gen]]
signature = 30 33 31 31 36 38 30 35 33 38 34 36 30 34 39 2E 72 33 75 38 2E 63 6F 6D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Inno Setup [APT10_Malware_Sample_Gen]]
signature = 30 36 32 35 2E 68 61 76 65 38 30 30 30 2E 63 6F 6D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Inno Setup [Equation_Kaspersky_TripleFantasy_Loader]]
signature = 4D 6F 6E 69 74 65 72 20 52 65 73 6F 75 72 63 65 20 50 72 6F 74 6F 63 6F 6C
ep_only = false
; src=dennislee928/firmware-research-demo

[Inno Setup [Equation_Kaspersky_TripleFantasy_Loader]]
signature = 4F 72 69 67 69 6E 61 6C 20 49 6E 6E 6F 76 61 74 69 6F 6E 73 2C 20 4C 4C 43
ep_only = false
; src=dennislee928/firmware-research-demo

[Inno Setup [Equation_Kaspersky_TripleFantasy_Loader]]
signature = 61 68 6C 68 63 69 62 2E 64 6C 6C
ep_only = false
; src=dennislee928/firmware-research-demo

[Inno Setup [Equation_Kaspersky_TripleFantasy_Loader]]
signature = 68 6E 65 74 63 66 67 2E 48 4E 65 74 47 65 74 53 68 61 72 69 6E 67 53 65 72 76 69 63 65 73 50 61 67 65
ep_only = false
; src=PinDemonium/PinDemonium

[Inno Setup [Equation_Kaspersky_TripleFantasy_Loader]]
signature = 68 6E 65 74 63 66 67 2E 49 63 66 47 65 74 44 79 6E 61 6D 69 63 46 77 50 6F 72 74 73
ep_only = false
; src=PinDemonium/PinDemonium

[Inno Setup [Equation_Kaspersky_TripleFantasy_Loader]]
signature = 68 6E 65 74 63 66 67 2E 49 63 66 47 65 74 4F 70 65 72 61 74 69 6F 6E 61 6C 4D 6F 64 65
ep_only = false
; src=PinDemonium/PinDemonium

[Inno Setup [Rombertik_CarbonGrabber_Panel_InstallScript]]
signature = 24 69 6E 73 65 72 74 20 3D 20 22 49 4E 53 45 52 54 20 49 4E 54 4F 20 60 6C 6F 67 73 60 20 28 60 69 64 60 2C 20 60 69 70 60 2C 20 60 6E 61 6D 65 60 2C 20 60 68 6F 73 74 60 2C 20 60 70 6F 73 74 60 2C 20 60 74 69 6D 65 60 2C 20 60 62 72 6F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Inno Setup [Rombertik_CarbonGrabber_Panel_InstallScript]]
signature = 60 68 6F 73 74 60 20 74 65 78 74 20 4E 4F 54 20 4E 55 4C 4C 2C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Inno Setup [Rombertik_CarbonGrabber_Panel_InstallScript]]
signature = 60 70 6F 73 74 60 20 74 65 78 74 20 4E 4F 54 20 4E 55 4C 4C 2C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[InstallShield (InstallShield 200)]
signature = 558BEC6AFF68????????68????????64A1????????50648925????????83C4??5356
; src=nop-74/unpackers

[JDPack (JDPack 1.01 -> JDPack  sign by linxer)]
signature = 60E8000000005D8BD581ED????????2B95????????81EA060000008995????????83BD????????00
; src=skylly3/CoolDumpper

[JDPack (JDPack 1.x / JDProtect 0.9)]
signature = 60E8000000005D8BD581EDC62B40002B956134400081EA0600000089956534400083BD69344000000F85BC030000C7856934400001000000B9880700008DB518
; src=skylly3/CoolDumpper

[JDPack (JDPack 2.x -> JDPac)]
signature = 558BEC6AFF6868514000680425400064A1000000
; src=nop-74/unpackers

[JDPack (JDPack V2.00 -> JDPack)]
signature = 558BEC6AFF68????????68????????64A1000000005064892500000000??????E801000000????????????050000000083C40C5D60E8000000005D8BD564FF3500000000EB??
; src=skylly3/CoolDumpper

[JDPack (JDProtect 0.9b -> JDPack  sign by linxer)]
signature = 60E8000000005D8BD581ED????????2B95????????81EA060000008995????????83BD????????000F85????????C785????????01000000B9????????8DB5????????8A85????????8A1E32C38806889D????????46E2EB????CC
; src=skylly3/CoolDumpper

[LZMA [APT_MAL_CISA_10365227_03_ClientUploader_Dec21]]
signature = 24 65 65 31 62 33 66 33 62 2D 62 31 33 63 2D 34 33 32 65 2D 61 34 36 31 2D 65 35 32 64 32 37 33 38 39 36 61 37
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[LZMA [APT_MAL_CISA_10365227_03_ClientUploader_Dec21]]
signature = 5F 49 73 52 65 70 47 ?? 44 65 63 6F 64 65 72 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[LZMA [BKDR_XZUtil_Script_CVE_2024_3094_Mar24_1]]
signature = 2F 62 61 64 2D 33 2D 63 6F 72 72 75 70 74 5F 6C 7A 6D 61 32 2E 78 7A 20 7C 20 74 72 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[LZMA [BKDR_XZUtil_Script_CVE_2024_3094_Mar24_1]]
signature = 2F 74 65 73 74 73 2F 66 69 6C 65 73 2F 67 6F 6F 64 2D 6C 61 72 67 65 5F 63 6F 6D 70 72 65 73 73 65 64 2E 6C 7A 6D 61 7C 65 76 61 6C 20 24 69 7C 74 61 69 6C 20 2D 63 20 2B 33 31 32 36 35 7C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[LZMA [BKDR_XZUtil_Script_CVE_2024_3094_Mar24_1]]
signature = 65 76 61 6C 20 24 7A 72 4B 63 4B 51
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MEW (MEW 5 1.0 -> Northfo)]
signature = BE5B004000AD91AD9353AD96565FACC0
; src=nop-74/unpackers

[MEW (MEW v10 - v11)]
signature = 50BE????????8DBE??????FF57
; src=salmanmallah/packerscope

[MEW (MEW v11 SE v1.2)]
signature = E9??????FF000000020000000C00
; src=salmanmallah/packerscope

[MEW (Mew 10 exe-coder 1.0 -> Northfox [HCC])]
signature = 33C0E9????FFFF6A
; src=nop-74/unpackers

[MEW (Mew 11 SE v1.2 (Eng) -> Northfo)]
signature = E9??????FF0C????000000000000000000??????00
; src=nop-74/unpackers

[MPRESS (MPRESS V0.71a-V0.75b -> MATCODE Software * Sign.)]
signature = 575653515255E810000000E87A0000005D5A595B5E5FE984010000E8000000005805840100008B3003F02BC08BFE66ADC1E00C8BC8AD2BC803F18BC8498A4439067405880431EBF48804312BC0AC0AC074378AC824
; src=nop-74/unpackers

[MPRESS (MPRESS V0.77b -> MATCODE Software * Sign.By.fly )]
signature = 60E80B000000E87700000061E975010000E8000000005805750100008B3003F02BC08BFE66ADC1E00C8BC8AD2BC803F18BC8498A4439067405880431EBF48804312BC03BFE733AAC0AC074358AC8243F80E1C0C1E0
; src=nop-74/unpackers

[MPRESS (MPRESS V0.85-V0.92 -> MATCODE Software * Sign.By)]
signature = 60E8000000005805480100008B3003F02BC08BFE66ADC1E00C8BC850AD2BC803F18BC857498A4439067405880431EBF48804312BC03BFE7328AC0AC074238AC8243FC1E01066AD80E140740F8BD68BCF03F0E85F00
; src=nop-74/unpackers

[MPRESS (MPRESS V0.97-V0.99 -> MATCODE Software * Sign.By)]
signature = 60E8000000005805490100008B3003F02BC08BFE66ADC1E00C8BC850AD2BC803F18BC857498A4439067405880431EBF48804312BC03BFE7328AC0AC074238AC8243FC1E01066AD80E140740F8BD68BCF03F0E86000
; src=nop-74/unpackers

[MPRESS (MPRESS V1.01 -> MATCODE Software * Sign.By.fly *)]
signature = 60E8000000005805????????8B3003F02BC08BFE66ADC1E00C8BC850AD2BC803F18BC85751498A4439067405880431EBF48804318BD68BCFE8560000005E5A83EA052BC93BCA73268BD9AC4124FE3CE875F24383C1
; src=nop-74/unpackers

[MPRESS (MPRESS V1.07-V1.25 -> MATCODE Software * Sign.By)]
signature = 60E80000000058059E0200008B3003F02BC08BFE66ADC1E00C8BC850AD2BC803F18BC85751498A4439067405880431EBF48804318BD68BCFE8560000005E5A83EA052BC93BCA73268BD9AC4124FE3CE875F24383C1
; src=nop-74/unpackers

[MPRESS (MPRESS v2.19)]
signature = 57565383EC40E8????????C7
; src=salmanmallah/packerscope

[MPRESS (MPRESS v2.xx)]
signature = 60E8000000005805????????8B3003F0
; src=salmanmallah/packerscope

[MPRESS [Dos_c]]
signature = 21 57 69 6E 33 32 20 2E 45 58 45 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MPRESS [Dos_c]]
signature = 3C 2F 62 6F 64 79 3E 3C 2F 68 74 6D 6C 3E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MPRESS [Dos_c]]
signature = 58 4F 4C 45 48 4C 50 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MPRESS [Packer__MPRESS]]
signature = 49 74 27 73 20 2E 4E 45 54 20 45 58 45
ep_only = false
; src=0netdbg/Detect-It-Easy

[MPRESS [mpress]]
signature = 2E 4D 50 52 45 53 53 31
ep_only = false
; src=jeffli678/unipacker

[MPRESS [mpress]]
signature = 2E 4D 50 52 45 53 53 32
ep_only = false
; src=jeffli678/unipacker

[MSI [APT17_Malware_Oct17_2]]
signature = 43 6F 6F 6B 69 65 3A 20 5F 5F 78 73 70 74 70 6C 75 73 3D 25 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT17_Malware_Oct17_2]]
signature = 68 74 74 70 3A 2F 2F 25 73 2F 6A 61 2D 4A 50 2F 32 30 31 35 2F 25 64 2F 25 64 2F 25 64 25 64 25 64 25 64 25 64 25 64 25 64 25 64 2E 67 69 66
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT17_Malware_Oct17_2]]
signature = 68 74 74 70 3A 2F 2F 73 65 72 76 69 63 65 73 2E 66 69 76 65 65 6D 6F 74 69 6F 6E 73 2E 63 6F 2E 6A 70
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT17_Malware_Oct17_Gen]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 38 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 31 3B 20 57 4F 57 36 34 3B 20 54 72 69 64 65 6E 74 2F 34 2E 30 3B 20 53 4C 43 43 32 3B 20 2E 4E 45 54 43 4C 52 20 32 2E 30 2E 35 30 37 32 37 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT17_Malware_Oct17_Gen]]
signature = 68 57 72 69 74 65 50 69 70 65 32 20 45 72 72 6F 72 3A 25 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT17_Malware_Oct17_Gen]]
signature = 68 74 74 70 3A 2F 2F 25 73 2F 69 6D 67 72 65 73 3F 71 3D 41 33 38 30 26 68 6C 3D 65 6E 2D 55 53 26 73 61 3D 58 26 62 69 77 3D 31 34 34 30 26 62 69 68 3D 38 30 39 26 74 62 6D 3D 69 73 75 73 26 74 62 6E 69 64 3D 61 4C 57 34 2D 4A 38 51 31 6C 6D 59 42 4D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT30_Sample_11]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 35 2E 30 3B 20 57 69 6E 33 32 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT30_Sample_11]]
signature = 53 79 73 74 65 6D 5C 43 75 72 72 65 6E 74 43 6F 6E 74 72 6F 6C 53 65 74 5C 63 6F 6E 74 72 6F 6C 5C 43 6F 6D 70 75 74 65 72 4E 61 6D 65 5C 43 6F 6D 70 75 74 65 72 4E 61 6D 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT30_Sample_11]]
signature = 6D 73 6F 66 73 63 61 6E 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_DarkHydrus_Jul18_3]]
signature = 4D 6F 7A 69 6C 6C 61 2F 35 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 39 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 30 3B 20 54 72 69 64 65 6E 74 2F 35 2E 30 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Kaspersky_Duqu2_SamsungPrint]]
signature = 49 6E 73 74 61 6C 6C 65 72 20 66 6F 72 20 70 72 69 6E 74 65 72 20 64 72 69 76 65 72 73 20 61 6E 64 20 61 70 70 6C 69 63 61 74 69 6F 6E 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Kaspersky_Duqu2_SamsungPrint]]
signature = 53 61 6D 73 75 6E 67 20 45 6C 65 63 74 72 6F 6E 69 63 73 20 43 6F 2E 2C 20 4C 74 64 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Kaspersky_Duqu2_msi3_32]]
signature = 4D 53 49 20 43 75 73 74 6F 6D 20 41 63 74 69 6F 6E 20 76 33
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Kaspersky_Duqu2_msi3_32]]
signature = 53 45 4C 45 43 54 20 60 55 73 65 72 4E 61 6D 65 60 20 46 52 4F 4D 20 60 43 75 73 74 6F 6D 55 73 65 72 41 63 63 6F 75 6E 74 73 60
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Kaspersky_Duqu2_msi3_32]]
signature = 53 45 4C 45 43 54 20 60 55 73 65 72 4E 61 6D 65 60 2C 20 60 50 61 73 73 77 6F 72 64 60 2C 20 60 41 74 74 72 69 62 75 74 65 73 60 20 46 52 4F 4D 20 60 43 75 73 74 6F 6D 55 73 65 72 41 63 63 6F 75 6E 74 73 60
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Kaspersky_Duqu2_procexp]]
signature = 6D 73 69 33 5F 33 32 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Kaspersky_Duqu2_procexp]]
signature = 6D 73 69 34 5F 33 32 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Kaspersky_Duqu2_procexp]]
signature = 73 76 63 6D 73 69 5F 33 32 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Lazarus_Aug18_Downloader_1]]
signature = 48 3A 5C 44 45 56 5C 54 4D 61 6E 61 67 65 72 5C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Lazarus_Aug18_Downloader_1]]
signature = 5A 3A 5C 6A 65 75 73 5C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Lazarus_Aug18_Downloader_1]]
signature = 5C 52 65 6C 65 61 73 65 5C 64 6C 6F 61 64 65 72 2E 70 64 62
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_MAL_CN_Unit78020_Sep15]]
signature = 47 45 54 20 68 74 74 70 3A 2F 2F 25 73 3A 25 64 2F 61 73 70 78 61 62 63 64 65 66 2E 61 73 70 3F 25 73 20 48 54 54 50 2F 31 2E 31
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_MAL_CN_Unit78020_Sep15]]
signature = 50 4F 53 54 20 68 74 74 70 3A 2F 2F 25 73 3A 25 64 2F 61 73 70 78 61 62 63 64 65 66 67 2E 61 73 70 3F 25 73 20 48 54 54 50 2F 31 2E 31
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_MAL_CN_Unit78020_Sep15]]
signature = 67 72 65 65 6E 73 6B 79 32 37 2E 76 69 63 70 2E 6E 65 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_MAL_Fujinama]]
signature = 27 28 29 2A 2B 2C 47 2D 2E 2F 30 31 32 33 34 35 36 37 38 39 3A
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_MAL_Fujinama]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 37 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 3B 20 53 56 31 3B 20 2E 4E 45 54 20 43 4C 52 20 32 2E 30 2E 35 30 37 32 37 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Malware_CommentCrew_MiniASP]]
signature = 5C 4D 69 6E 69 41 73 70 34 5C 52 65 6C 65 61 73 65 5C 4D 69 6E 69 41 73 70 2E 70 64 62
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Malware_CommentCrew_MiniASP]]
signature = 64 3A 5C 63 6F 6D 6D 61 6E 64 2E 74 78 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Malware_CommentCrew_MiniASP]]
signature = 72 75 6E 20 68 74 74 70 3A 2F 2F 25 73 2F 6C 6F 67 6F 2E 70 6E 67 20 73 65 74 75 70 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Malware_PutterPanda_Gen4]]
signature = 25 73 25 73 25 64 25 64
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [APT_Malware_PutterPanda_Gen4]]
signature = 43 72 65 61 74 65 20 66 69 6C 65 20 66 61 69 6C 65 64
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [APT_Malware_PutterPanda_Gen4]]
signature = 49 6E 74 65 72 6E 65 74 20 63 6F 6E 6E 65 63 74 20 65 72 72 6F 72 3A 25 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Malware_PutterPanda_Gen4]]
signature = 49 6E 76 61 6C 69 64 20 75 72 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Malware_PutterPanda_Gen4]]
signature = 50 72 6F 78 79 2D 41 75 74 68 6F 72 69 7A 61 74 69 6F 6E 3A 42 61 73 69 63 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Malware_PutterPanda_Gen4]]
signature = 64 6F 77 6E 20 66 69 6C 65 20 73 75 63 63 65 73 73
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [APT_Malware_PutterPanda_Rel_2]]
signature = 48 74 74 70 51 75 65 72 79 49 6E 66 6F 20 66 61 69 6C 65 64 3A 25 64
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [APT_Malware_PutterPanda_Rel_2]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 43 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 36 2E 30 3B 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Malware_PutterPanda_Rel_2]]
signature = 50 72 6F 78 79 2D 41 75 74 68 6F 72 69 7A 61 74 69 6F 6E 3A 42 61 73 69 63
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [APT_Malware_PutterPanda_Rel_2]]
signature = 68 74 74 70 3A 2F 2F 75 70 64 61 74 65 2E 6B 6F 6E 61 6D 69 64 61 74 61 2E 63 6F 6D 2F 74 65 73 74 2F 7A 6C 2F 73 6F 70 68 6F 73 2F 74 64 2F 69 6E 64 65 78 2E 64 61 74 3F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Malware_PutterPanda_Rel_2]]
signature = 68 74 74 70 3A 2F 2F 75 70 64 61 74 65 2E 6B 6F 6E 61 6D 69 64 61 74 61 2E 63 6F 6D 2F 74 65 73 74 2F 7A 6C 2F 73 6F 70 68 6F 73 2F 74 64 2F 72 65 73 75 6C 74 2F 72 7A 2E 64 61 74 3F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Malware_PutterPanda_Rel_2]]
signature = 72 65 61 64 20 66 69 6C 65 20 65 72 72 6F 72 3A 25 64
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [APT_Tick_HomamDownloader_Jun18]]
signature = 4D 73 74 72 61 79 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Tick_HomamDownloader_Jun18]]
signature = 63 6D 64 20 2F 63 20 68 6F 73 74 6E 61 6D 65 20 3E 3E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_Tick_HomamDownloader_Jun18]]
signature = 6D 73 75 70 64 61 74 61 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_apt_duqu2_loaders]]
signature = 47 6C 6F 62 61 6C 5C 7B 42 35 34 45 33 32 36 38 2D 44 45 31 45 2D 34 63 31 65 2D 41 36 36 37 2D 32 35 39 36 37 35 31 34 30 33 41 44 7D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_apt_duqu2_loaders]]
signature = 53 45 4C 45 43 54 20 60 25 73 60 20 46 52 4F 4D 20 60 25 73 60 20 57 48 45 52 45 20 60 25 73 60 3D 27 43 41 44 61 74 61 25 69 27
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [APT_apt_duqu2_loaders]]
signature = 53 45 4C 45 43 54 20 60 44 61 74 61 60 20 46 52 4F 4D 20 60 42 69 6E 61 72 79 60 20 57 48 45 52 45 20 60 4E 61 6D 65 60 3D 27 43 72 79 70 74 48 61 73 68 25 69 27
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [AthenaIRC]]
signature = 25 73 20 25 73 20 3A 25 73 20 46 54 50 20 55 70 6C 6F 61 64 3A 20 46 61 69 6C 65 64
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [AthenaIRC]]
signature = 25 73 20 25 73 20 3A 25 73 20 49 52 43 20 57 61 72 3A 20 46 6C 6F 6F 64 20 73 74 61 72 74 65 64 20 5B 54 79 70 65 3A 20 25 73 20 7C 20 54 61 72 67 65 74 3A 20 25 73 5D
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [AthenaIRC]]
signature = 25 73 20 25 73 20 3A 25 73 20 4C 41 59 45 52 34 20 43 6F 6D 62 6F 20 46 6C 6F 6F 64 3A 20 53 74 6F 70 70 65 64
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Backdoor_Nitol_Jun17]]
signature = 54 43 50 43 6F 6E 6E 65 63 74 46 6C 6F 6F 64 54 68 72 65 61 64 2E 74 61 72 67 65 74 20 3D 20 25 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Backdoor_Nitol_Jun17]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 25 64 2E 30 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 25 64 2E 30 3B 20 4D 79 49 45 20 33 2E 30 31 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Backdoor_Nitol_Jun17]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 25 64 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 25 64 2E 31 3B 20 53 56 31 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [BlackEnergy_BE_2]]
signature = 3C 64 65 73 63 72 69 70 74 69 6F 6E 3E 20 57 69 6E 64 6F 77 73 20 73 79 73 74 65 6D 20 75 74 69 6C 69 74 79 20 73 65 72 76 69 63 65 20 20 3C 2F 64 65 73 63 72 69 70 74 69 6F 6E 3E
ep_only = false
; src=dennislee928/firmware-research-demo

[MSI [BlackEnergy_BE_2]]
signature = 57 69 6E 64 6F 77 73 53 79 73 55 74 69 6C 69 74 79 20 2D 20 55 6E 69 63 6F 64 65
ep_only = false
; src=dennislee928/firmware-research-demo

[MSI [BlackEnergy_BE_2]]
signature = 6D 73 69 65 78 65 63 2E 65 78 65
ep_only = false
; src=dennislee928/firmware-research-demo

[MSI [BronzeButler_Daserf_C_1]]
signature = 25 55 53 45 52 50 52 4F 46 49 4C 45 25 5C 53 79 73 74 65 6D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [BronzeButler_Daserf_C_1]]
signature = 28 63 29 20 32 30 31 30 20 44 59 41 4D 41 52 20 45 6E 47 69 6E 65 65 72 69 6E 47 2C 20 41 6C 6C 20 72 69 67 68 74 73 20 72 65 73 65 72 76 65 64 2C 20 68 74 74 70 3A 2F 2F 77 77 77 2E 64 79 61 6D 61 72 2E 63 6F 6D 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [BronzeButler_Daserf_C_1]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 38 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 3B 20 53 56 31 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [BronzeButler_Daserf_Delphi_1]]
signature = 20 49 6E 6A 65 63 74 50 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [BronzeButler_Daserf_Delphi_1]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 31 31 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 31 3B 20 53 56 31 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [BronzeButler_Daserf_Delphi_1]]
signature = 74 50 72 6F 63 65 73 73 3A
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [BronzeButler_UACBypass_1]]
signature = 25 70 72 6F 67 72 61 6D 66 69 6C 65 73 25 69 6E 74 65 72 6E 65 74 20 65 78 70 6C 6F 72 65 72 69 65 78 70 6C 6F 72 65 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [BronzeButler_UACBypass_1]]
signature = 45 6C 65 76 61 74 69 6F 6E 3A 41 64 6D 69 6E 69 73 74 72 61 74 6F 72 21 6E 65 77 3A 7B 33 61 64 30 35 35
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [BronzeButler_UACBypass_1]]
signature = 5C 52 65 6C 65 61 73 65 5C 42 79 70 61 73 73 55 61 63 44 6C 6C 2E 70 64 62
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_Honker_D_injection_V2_32]]
signature = 2F 74 66 74 70 20 2D 69 20 32 31 39 2E 31 33 34 2E 34 36 2E 32 34 35 20 67 65 74 20 39 34 39 33 2E 65 78 65 20 63 3A 5C 39 33 39 34 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_Honker_D_injection_V2_32]]
signature = 4D 69 73 73 69 6E 67 20 25 73 20 70 72 6F 70 65 72 74 79 28 43 6F 6D 6D 61 6E 64 54 65 78 74 20 64 6F 65 73 20 6E 6F 74 20 72 65 74 75 72 6E 20 61 20 72 65 73 75 6C 74 20 73 65 74 7B 45 72 72 6F 72 20 63 72 65 61 74 69 6E 67 20 6F 62 6A 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_Honker_D_injection_V2_32]]
signature = 55 73 61 67 65 3A 25 73 20 75 73 65 72 6E 61 6D 65 20 70 61 73 73 77 6F 72 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_Honker_FTP_scanning]]
signature = 3F 3D 4D 4F 44 55 4C 45
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_Honker_FTP_scanning]]
signature = 6E 49 4E 65 74 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_Honker_Md5CrackTools]]
signature = 2C 3C 61 20 68 72 65 66 3D 27 69 6E 64 65 78 2E 70 68 70 3F 63 3D 31 26 74 79 70 65 3D 6D 64 35 26 68 61 73 68 3D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_Honker_WordpressScanner]]
signature = 23 69 66 20 21 64 65 66 69 6E 65 64 28 41 46 58 5F 52 45 53 4F 55 52 43 45 5F 44 4C 4C 29 20 7C 7C 20 64 65 66 69 6E 65 64 28 41 46 58 5F 54 41 52 47 5F 43 48 53 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_Honker_WordpressScanner]]
signature = 28 68 74 74 70 3A 2F 2F 77 77 77 2E 65 79 75 79 61 6E 2E 63 6F 6D 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_Honker_shell_brute_tool]]
signature = 68 74 74 70 3A 2F 2F 32 34 68 61 63 6B 2E 63 6F 6D 2F 78 79 61 64 6D 69 6E 2E 61 73 70
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_Tools_PcShare]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 36 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 30 3B 20 2E 4E 45 54 20 43 4C 52 20 31 2E 31 2E 34 33 32 32 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_Tools_PcShare]]
signature = 68 74 74 70 3A 2F 2F 77 77 77 2E 70 63 73 68 61 72 65 73 2E 63 6E 2F 70 63 73 68 61 72 65 32 30 30 2F 6C 6F 73 74 70 61 73 73 2E 61 73 70
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_Tools_PcShare]]
signature = 74 69 74 6C 65 3D 25 73 25 73 2D 25 73 3B 69 64 3D 25 73 3B 68 77 6E 64 3D 25 64 3B 6D 61 69 6E 68 77 6E 64 3D 25 64 3B 6D 61 69 6E 70 72 6F 63 65 73 73 3D 25 64 3B 63 6D 64 3D 25 64 3B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_disclosed_20180208_Mal1]]
signature = 25 53 79 73 74 65 6D 52 6F 6F 74 25 5C 73 79 73 74 65 6D 33 32 5C 74 65 72 6D 73 72 76 68 61 63 6B 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_disclosed_20180208_Mal1]]
signature = 74 61 73 6B 6B 69 6C 6C 20 2F 66 20 2F 69 6D 20 63 6D 64 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_disclosed_20180208_Mal1]]
signature = 74 61 73 6B 6B 69 6C 6C 20 2F 66 20 2F 69 6D 20 6D 73 74 73 63 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CN_disclosed_20180208_lsls]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 20 4D 6F 7A 69 6C 6C 61 2F 35 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 31 30 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 31 3B 20 57 4F 57 36 34 3B 20 54 72 69 64 65 6E 74 2F 36 2E 30 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [COMBOS_APT1]]
signature = 2D 2D 2D 5B 20 56 69 72 74 75 61 6C 20 53 68 65 6C 6C 5D 2D 2D 2D
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [COMBOS_APT1]]
signature = 4D 6F 7A 69 6C 6C 61 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 37 2E 30 3B 20 57 69 6E 33 32 29
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [COMBOS_APT1]]
signature = 4D 6F 7A 69 6C 6C 61 35 2E 31 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 38 2E 30 3B 20 57 69 6E 33 32 29
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Casper_Backdoor_x86]]
signature = 22 48 6F 73 74 20 50 72 6F 63 65 73 73 20 66 6F 72 20 57 69 6E 64 6F 77 73 20 53 65 72 76 69 63 65 73 22
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Casper_Backdoor_x86]]
signature = 22 73 76 63 68 6F 73 74 2E 65 78 65 22
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Casper_Backdoor_x86]]
signature = 5C 4D 6F 7A 69 6C 6C 61 5C 46 69 72 65 66 6F 78 5C 50 72 6F 66 69 6C 65 73 5C 2A
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Casper_Backdoor_x86]]
signature = 5C 52 6F 61 6D 69 6E 67 5C 4D 6F 7A 69 6C 6C 61 5C 46 69 72 65 66 6F 78 5C 50 72 6F 66 69 6C 65 73 5C 2A
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Casper_Backdoor_x86]]
signature = 5C 55 73 65 72 73 5C 2A
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Casper_Backdoor_x86]]
signature = 66 69 72 65 66 6F 78 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [ChatGPT_Stealer_CMD_Batch]]
signature = 2D 4E 6F 50 72 6F 66 69 6C 65
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[MSI [ChatGPT_Stealer_CMD_Batch]]
signature = 45 78 65 63 75 74 69 6F 6E 50 6F 6C 69 63 79 20 42 79 70 61 73 73
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[MSI [ChatGPT_Stealer_CMD_Batch]]
signature = 57 69 6E 64 6F 77 53 74 79 6C 65 20 48 69 64 64 65 6E
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[MSI [ChatGPT_Stealer_JSLoader_Logic]]
signature = 5B 22 68 74 74 70 3A 2F 2F
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[MSI [ChatGPT_Stealer_JSLoader_Logic]]
signature = 62 61 35 36 38 62 36 62 66 33 32 62 65 32 65 31 30 36 32 33 36 32 32 61 37 64 36 63 33 32 37 64 32 30 38 33 35 35 32 34 65 64 34 66 32 64 61 64 64 31 63 36 64 32 65 33 62 30 64 35 34 37 64 39
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[MSI [ChatGPT_Stealer_JSLoader_Logic]]
signature = 65 79 4A 68 62 47 63 69 4F 69 4A 49 55 7A 49 31 4E 69 49 73 49 6E 52 35 63 43 49 36 49 6B 70 58 56 43 4A 39
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[MSI [ChatGPT_Trial_Stealer_MSI_Installer]]
signature = 65 63 68 6F 5F 61 70 70
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[MSI [Chinese_Hacktool_1014]]
signature = 49 45 58 54 32 5F 49 44 43 5F 48 4F 52 5A 4C 49 4E 45 4D 4F 56 45 43 55 52 53 4F 52
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Chinese_Hacktool_1014]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 36 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 30 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Chinese_Hacktool_1014]]
signature = 52 65 70 6C 79 2D 54 6F 3A 20 25 73
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Chinese_Hacktool_1014]]
signature = 68 74 6D 6C 20 68 74 6D 20 68 74 78 20 61 73 70
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Chinese_Hacktool_1014]]
signature = 6D 73 63 74 6C 73 5F 70 72 6F 67 72 65 73 73 33 32
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [CobaltGang_Malware_Aug17_2]]
signature = 4D 6F 7A 69 6C 6C 61 2F 35 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 39 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 31 3B 20 57 4F 57 36 34 3B 20 54 72 69 64 65 6E 74 2F 35 2E 30 3B 20 42 4F 49 45 39 3B 45 4E 47 42 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Codoso_CustomTCP_3]]
signature = 43 4F 4E 4E 45 43 54 20 25 73 3A 25 64 20 48 54 54 70 2F 31 2E 31
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Codoso_CustomTCP_3]]
signature = 43 4F 4E 4E 45 43 54 20 25 73 3A 25 64 20 68 54 54 50 2F 31 2E 31
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Codoso_CustomTCP_3]]
signature = 44 6E 73 41 70 69 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Codoso_CustomTCP_3]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 39 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 31 3B 20 54 72 69 64 65 6E 74 2F 34 2E 30 3B 29
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Codoso_CustomTCP_3]]
signature = 69 70 68 6C 70 61 70 69 2E 64 6C 6C
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Codoso_CustomTCP_3]]
signature = 73 6F 66 74 57 41 52 45 5C 4D 69 63 72 6F 73 6F 66 74 5C 57 69 6E 64 6F 77 73 5C 43 75 72 72 65 6E 74 56 65 72 73 69 6F 6E 5C 49 6E 74 65 72 6E 65 74 20 53 65 74 74 69 6E 67 73 5C 5A 6F 6E 65 4D 61 70 5C 44 6F 6D 61 69 6E 73 5C 25 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CookieTools2]]
signature = 4D 53 49 45 20 35 2E 35 3B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CookieTools2]]
signature = 69 70 2E 61 73 70 3F 49 50 3D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [CookieTools2]]
signature = 77 77 77 2E 67 78 67 6C 2E 63 6F 6D 26 77 77 77 2E 67 78 67 6C 2E 6E 65 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [DAIRY_APT1]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 37 2E 30 3B 29
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Duqu2_Generic1]]
signature = 6D 73 69 73 76 63 5F 33 32 40
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Duqu2_Sample1]]
signature = 53 45 4C 45 43 54 20 60 44 61 74 61 60 20 46 52 4F 4D 20 60 42 69 6E 61 72 79 60 20 57 48 45 52 45 20 60 4E 61 6D 65 60 3D 27 25 73 25 69 27
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Duqu2_UAs]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 37 2E 30 62 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 3B 20 46 44 4D 3B 20 2E 4E 45 54 20 43 4C 52 20 31 2E 31 2E 34 33 32 32 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Duqu2_UAs]]
signature = 4D 6F 7A 69 6C 6C 61 2F 35 2E 30 20 28 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 31 3B 20 55 3B 20 72 75 3B 20 72 76 3A 35 2E 30 2E 31 2E 36 29 20 47 65 63 6B 6F 2F 32 30 31 31 30 35 30 31 20 46 69 72 65 66 6F 78 2F 35 2E 30 2E 31 20 46 69 72 65 66 6F 78 2F 35 2E 30 2E 31
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Duqu2_UAs]]
signature = 4D 6F 7A 69 6C 6C 61 2F 35 2E 30 20 28 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 31 3B 20 57 4F 57 36 34 29 20 41 70 70 6C 65 57 65 62 4B 69 74 2F 35 33 35 2E 37 20 28 4B 48 54 4D 4C 2C 20 6C 69 6B 65 20 47 65 63 6B 6F 29 20 43 68 72 6F 6D 65 2F 31 36 2E 30 2E 39 31 32 2E 36 33 20 53 61 66 61 72 69 2F 35 33 35 2E 37 78 73 35 44 39 72 52 44 46 70 67 32 67
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Emdivi_Gen1]]
signature = 20 2F 64 65 6C 20 2F 79 20 26 20
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Emdivi_Gen1]]
signature = 64 65 6C 20 25 54 65 6D 70 25 5C 2A 2E 65 78 65 20 25 54 65 6D 70 25 5C 2A 2E 64 6C 6C 20 25 54 65 6D 70 25 5C 2A 2E 62 61 74 20 25 54 65 6D 70 25 5C 2A 2E 70 73 31 20 25 54 65 6D 70 25 5C 2A 2E 63 6D 64 20 2F 66 20 2F 71
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Emdivi_Gen1]]
signature = 68 74 74 70 3A 2F 2F 77 77 77 2E 6D 73 66 74 6E 63 73 69 2E 63 6F 6D
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Emdivi_Gen1]]
signature = 6E 65 74 20 75 73 65 20 7C 20 66 69 6E 64 20 2F 69 20 22 63 24 22
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Emdivi_Gen1]]
signature = 75 73 65 72 43 6F 6E 74 72 6F 6C 2D 76 38 30 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Emdivi_Gen1]]
signature = 77 6D 69 63 20 6E 74 65 76 65 6E 74 6C 6F 67 20 77 68 65 72 65 20 66 69 6C 65 6E 61 6D 65 3D 22 53 65 63 45 76 65 6E 74 22 20 63 61 6C 6C 20 63 6C 65 61 72 65 76 65 6E 74 6C 6F 67
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Emdivi_Gen3]]
signature = 2F 65 6E 2D 75 73 2F 64 65 66 61 75 6C 74 2E 61 73 70 78
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Emdivi_Gen3]]
signature = 2F 6E 63 73 69 2E 74 78 74
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Emissary_APT_Malware_1]]
signature = 43 44 6C 6C 41 70 70 3A 3A 49 6E 69 74 49 6E 73 74 61 6E 63 65 28 29 20 2D 20 45 76 6E 65 74 20 63 72 65 61 74 65 20 73 75 63 63 65 73 73 66 75 6C 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Emissary_APT_Malware_1]]
signature = 44 6F 77 6E 6C 6F 61 64 46 69 6C 65 20 2D 20 65 78 63 65 70 74 69 6F 6E 3A 25 73 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Emissary_APT_Malware_1]]
signature = 55 70 6C 6F 61 64 46 69 6C 65 20 2D 20 45 6E 63 72 79 70 74 42 75 66 66 65 72 20 45 72 72 6F 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Emissary_APT_Malware_1]]
signature = 63 6D 64 2E 65 78 65 20 2F 63 20 25 73 20 3E 20 25 73
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Emissary_APT_Malware_1]]
signature = 65 78 65 63 75 74 65 20 63 6D 64 20 74 69 6D 65 6F 75 74 2E
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Emissary_APT_Malware_1]]
signature = 72 75 6E 64 6C 6C 33 32 2E 65 78 65 20 22 25 73 22 2C 53 65 74 74 69 6E 67
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [EquationGroup_envisioncollision]]
signature = 24 75 61 2D 3E 61 67 65 6E 74 28 22 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 36 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 30 29 22 29 3B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [EquationGroup_envisioncollision]]
signature = 57 69 6E 64 6F 77 20 33 3A 20 24 30 20 2D 55 61 64 6D 69 6E 20 2D 50 70 61 73 73 77 6F 72 64 20 2D 69 31 32 37 2E 30 2E 30 2E 31 20 2D 44 69 70 62 6F 61 72 64 20 2D 63 5C 22 73 6C 65 65 70 20 35 30 30 7C 6E 63
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [EquationGroup_envisioncollision]]
signature = 6D 79 73 71 6C 20 5C 24 44 20 2D 2D 68 6F 73 74 3D 5C 24 48 20 2D 2D 75 73 65 72 3D 5C 24 55 20 2D 2D 70 61 73 73 77 6F 72 64 3D 5C 22 5C 24 50 5C 22 20 2D 65 20 5C 22 73 65 6C 65 63 74 20 2A 20 66 72 6F 6D 20 5C 24 54
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Explosion_Generic_1]]
signature = 25 64 72 70 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Explosion_Generic_1]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 20 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 37 2E 30 3B 20 4D 53 49 45 20 36 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 3B 20 2E 4E 45 54 20 43 4C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Explosion_Generic_1]]
signature = 61 75 74 6F 72 75 6E 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Explosive_UA]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 37 2E 30 3B 20 4D 53 49 45 20 36 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 3B 20 2E 4E 45 54 20 43 4C 52 20 32 2E 30 2E 35 30 37 32 37 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [FourElementSword_T9000]]
signature = 25 73 5C 74 65 6D 70 5C 48 48 48 48 2E 64 61 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [FourElementSword_T9000]]
signature = 44 3A 5C 57 4F 52 4B 5C 54 39 30 30 30 5C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [FourElementSword_T9000]]
signature = 45 6C 65 76 61 74 65 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Gen_Trojan_Mikey]]
signature = 25 73 20 25 73 3A 25 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Gen_Trojan_Mikey]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 36 2E 30 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 30 3B 20 4D 79 49 45 20 33 2E 30 31 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Gen_Trojan_Mikey]]
signature = 6E 75 52 5C 6E 6F 69 73 72 65 56 74 6E 65 72 72 75 43 5C 73 77 6F 64 6E 69 57 5C 74 66 6F 73 6F 72 63 69 4D 5C 45 52 41 57 54 46 4F 53
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [GhostDragon_Gh0stRAT_Sample2]]
signature = 4D 6F 7A 69 6C 6C 61 2F 35 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 31 30 2E 30 3B 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [GhostDragon_Gh0stRAT_Sample2]]
signature = 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 31 3B 20 54 72 69 64 65 6E 74 2F 36 2E 30 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [GhostDragon_Gh0stRAT_Sample2]]
signature = 73 65 65 6B 69 6E 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [GoldDragon_Ghost419_RAT]]
signature = 57 65 62 4B 69 74 46 6F 72 6D 42 6F 75 6E 64 61 72 79 77 68 70 46 78 4D 42 65 31 39 63 53 6A 46 6E 47
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [GoldDragon_Ghost419_RAT]]
signature = 5C 4D 69 63 72 6F 73 6F 66 74 5C 48 4E 43 5C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [GoldDragon_Ghost419_RAT]]
signature = 5C 61 6E 74 65 72 6E 65 74 20 61 62 70 6C 6F 72 65 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HDRoot_Sample_Jul17_2]]
signature = 63 6F 6D 70 6F 73 65 2E 61 73 70 78 3F 73 3D 25 34 58 25 34 58 25 34 58 25 34 58 25 34 58 25 34 58
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HDRoot_Sample_Jul17_2]]
signature = 68 74 74 70 3A 2F 2F 62 61 62 65 6C 66 69 73 68 2E 79 61 68 6F 6F 2E 63 6F 6D 2F 74 72 61 6E 73 6C 61 74 65 5F 75 72 6C 3F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HDRoot_Sample_Jul17_2]]
signature = 68 74 74 70 3A 2F 2F 6D 69 63 72 6F 73 6F 66 74 63 6F 6D 70 61 6E 79 77 6F 72 6B 2E 68 74 6D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HKTL_CN_update_PcMain]]
signature = 53 4F 46 54 57 41 52 45 5C 43 6C 61 73 73 65 73 5C 48 54 54 50 5C 73 68 65 6C 6C 5C 6F 70 65 6E 5C 63 6F 6D 6D 61 6E 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HKTL_CN_update_PcMain]]
signature = 53 4F 46 54 57 41 52 45 5C 4D 69 63 72 6F 73 6F 66 74 5C 57 69 6E 64 6F 77 73 20 4E 54 5C 43 75 72 72 65 6E 74 56 65 72 73 69 6F 6E 5C 53 76 63 48 6F 73 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HKTL_CN_update_PcMain]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 20 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 37 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 32 3B 20 2E 4E 45 54 20 43 4C 52 20 31 2E 31 2E 34 33 32 32
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HackingTeam_Elevator_EXE]]
signature = 43 3A 5C 5C 57 69 6E 64 6F 77 73 5C 5C 53 79 73 6E 61 74 69 76 65 5C 5C 6E 74 6F 73 6B 72 6E 6C 2E 65 78 65
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [HackingTeam_Elevator_EXE]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 37 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 31 3B 20 57 4F 57 36 34 3B 20 54 72 69 64 65 6E 74 2F 35 2E 30 3B 20 53 4C 43 43 32 3B 20 2E 4E 45 54 20 43 4C 52 20 32 2E 30 2E 35 30 37 32 37 3B 20 2E 4E 45 54 20 43 4C 52 20 33 2E 35 2E 33 30 37 32 39 3B 20 2E 4E 45 54 20 43 4C 52 20 33
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HackingTeam_Elevator_EXE]]
signature = 5B 2A 5D 20 4C 6F 61 64 65 72 43 6F 6E 66 69 67 20 25 70
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HackingTeam_Elevator_EXE]]
signature = 5B 2A 5D 20 74 72 61 76 65 72 73 69 6E 67 20 70 72 6F 63 65 73 73 65 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HackingTeam_Elevator_EXE]]
signature = 5C 53 79 73 74 65 6D 52 6F 6F 74 5C 73 79 73 74 65 6D 33 32 5C 43 49 2E 64 6C 6C
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [HackingTeam_Elevator_EXE]]
signature = 5C 73 79 73 6E 61 74 69 76 65 5C 43 49 2E 64 6C 6C
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Hacktools_CN_JoHor_Posts_Killer]]
signature = 20 20 28 20 2F 73 20 29 20 3A
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Hacktools_CN_JoHor_Posts_Killer]]
signature = 47 45 54 20 5B 41 63 63 65 73 73 20 50 6F 69 6E 74 5D 20 48 54 54 50 2F 31 2E 31
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Hacktools_CN_JoHor_Posts_Killer]]
signature = 4A 6F 48 6F 72 5F 50 6F 73 74 73 5F 4B 69 6C 6C 65 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Hacktools_CN_JoHor_Posts_Killer]]
signature = 4D 75 6C 74 69 74 68 72 65 61 64 69 6E 67 20 50 6F 73 74 73 5F 53 65 6E 64 20 4B 69 6C 6C 65 72
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Hacktools_CN_JoHor_Posts_Killer]]
signature = 54 68 65 20 70 72 6F 67 72 61 6D 27 73 20 6E 65 65 64 20 66 69 6C 65 73 20 77 61 73 20 6E 6F 74 20 65 78 69 73 74 21
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Hacktools_CN_JoHor_Posts_Killer]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 20 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 36 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 3B 20 53 56 31 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HiddenCobra_BANKSHOT_Gen]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 38 2E 30 3B 20 57 69 6E 33 32 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HiddenCobra_BANKSHOT_Gen]]
signature = 50 72 6F 78 79 2D 43 6F 6E 6E 65 63 74 69 6F 6E 3A 20 6B 65 65 70 2D 61 6C 69 76 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HiddenCobra_BANKSHOT_Gen]]
signature = 72 48 54 54 50 2F 31 2E 31 20 32 30 30 20 43 6F 6E 6E 65 63 74 69 6F 6E 20 65 73 74 61 62 6C 69 73 68 65 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HttpBrowser_RAT_dropper_Gen1]]
signature = 31 30 30 31 3D 63 6D 64 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HttpBrowser_RAT_dropper_Gen1]]
signature = 31 30 30 32 3D 2F 63 20 64 65 6C 20 2F 71 20 25 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HttpBrowser_RAT_dropper_Gen1]]
signature = 31 30 30 33 3D 53 68 65 6C 6C 45 78 65 63 75 74 65 41
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HttpBrowser_RAT_dropper_Gen1]]
signature = 31 30 30 34 3D 53 65 74 54 68 72 65 61 64 50 72 69 6F 72 69 74 79
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [HttpBrowser_RAT_dropper_Gen1]]
signature = 6E 61 76 6C 75 2E 64 6C 6C 55 54
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [HttpBrowser_RAT_dropper_Gen1]]
signature = 73 73 6F 6E 73 76 72 2E 65 78 65 55 54
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [HttpBrowser_RAT_dropper_Gen2]]
signature = 56 50 44 4E 5F 4C 55 2E 65 78 65 55 54
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HttpBrowser_RAT_dropper_Gen2]]
signature = 5C 73 73 6F 6E 73 76 72 2E 65 78 65
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [HttpBrowser_RAT_dropper_Gen2]]
signature = 6E 61 76 6C 75 2E 64 6C 6C 2E 75 72 6C 55 54
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HttpBrowser_RAT_dropper_Gen2]]
signature = 70 6E 69 70 63 6E 2E 64 6C 6C 55 54
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [HttpBrowser_RAT_dropper_Gen2]]
signature = 8b 45 0c 83 38 00 0f 84 98
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [HttpBrowser_RAT_dropper_Gen2]]
signature = e8 dd 07 00 00 ff 35 d8 fb 40 00 8b 35 7c a0 40
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Industroyer_Malware_1]]
signature = 53 59 53 54 45 4D 5C 43 75 72 72 65 6E 74 43 6F 6E 74 72 6F 6C 53 65 74 5C 53 65 72 76 69 63 65 73 5C 25 6C 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Industroyer_Malware_1]]
signature = 53 59 53 5F 42 41 53 43 4F 4E 2E 43 4F 4D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Industroyer_Malware_1]]
signature = 68 61 73 6C 6F 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [IronPanda_Malware2]]
signature = 2F 63 20 64 65 6C 20 2F 71 20 25 73
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [IronPanda_Malware2]]
signature = 5C 73 65 74 75 70 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [IronPanda_Malware2]]
signature = 6D 73 69 2E 64 6C 6C 2E 75 72 6C 55 54
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [IronPanda_Malware2]]
signature = 6D 73 69 2E 64 6C 6C 55 54
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [IronPanda_Malware2]]
signature = 73 65 74 75 70 2E 65 78 65 55 54
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [KURTON_APT1]]
signature = 21 28 2A 40 29 28 21 40 50 4F 52 54 21 28 2A 40 29 28 21 40 55 52 4C
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [KURTON_APT1]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 38 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 29
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [KURTON_APT1]]
signature = 4D 79 54 6D 70 46 69 6C 65 2E 44 61 74
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Keylogger_CN_APT]]
signature = 25 73 57 69 6E 64 6F 77 73 20 4E 54 20 25 64 2E 25 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Keylogger_CN_APT]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 36 2E 30 3B 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Keylogger_CN_APT]]
signature = 61 74 74 72 69 62 20 2D 73 20 2D 68 20 2D 72 20 63 3A 5C 6E 74 6C 64 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [LONGRUN_APT1]]
signature = 25 73 5C 25 63 25 63 25 63 25 63 25 63 25 63 25 63
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [LONGRUN_APT1]]
signature = 44 63 72 79 70 74 69 6F 6E 20 45 72 72 6F 72 21 20 49 6E 76 61 6C 69 64 20 43 68 61 72 61 63 74 65 72
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [LONGRUN_APT1]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 3B 20 4D 53 49 45 20 37 2E 30 3B 20 54 72 69 64 65 6E 74 2F 34 2E 30 29
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [MALWARE_Win_Phoenix]]
signature = 43 52 59 50 54 50 52 4F 54 45 43 54 5F
ep_only = false
; src=horsicq/Detect-It-Easy

[MSI [MALWARE_Win_Phoenix]]
signature = 43 68 72 6F 6D 65 5F 4B 69 6C 6C 65 72
ep_only = false
; src=horsicq/Detect-It-Easy

[MSI [MALWARE_Win_Phoenix]]
signature = 43 6C 69 70 62 6F 61 72 64 6C 6F 67 2E 74 78 74
ep_only = false
; src=horsicq/Detect-It-Easy

[MSI [MAL_ELF_VPNFilter_2]]
signature = 2F 74 6D 70 2F 63 6C 69 65 6E 74 2E 6B 65 79
ep_only = false
; src=dennislee928/firmware-research-demo

[MSI [MAL_ELF_VPNFilter_2]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 20 4D 6F 7A 69 6C 6C 61 2F 35 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 38 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 32 3B 20 54 72 69 64 65 6E 74 2F 34 2E 30 29
ep_only = false
; src=dennislee928/firmware-research-demo

[MSI [MAL_ELF_VPNFilter_3]]
signature = 43 4F 4E 46 49 47 2E 54 4F 52 2E 6E 61 6D 65 3A
ep_only = false
; src=dennislee928/firmware-research-demo

[MSI [MAL_ELF_VPNFilter_3]]
signature = 45 78 65 63 75 74 65 20 62 79 20 73 68 65 6C 6C 5B 25 64 5D 3A
ep_only = false
; src=dennislee928/firmware-research-demo

[MSI [MAL_ELF_VPNFilter_3]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 20 4D 6F 7A 69 6C 6C 61 2F 36 2E 31 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 39 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 33 3B 20 54 72 69 64 65 6E 74 2F 35 2E 30 29
ep_only = false
; src=dennislee928/firmware-research-demo

[MSI [MAL_Emdivi_Gen3]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 38 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 3B 20 53 56 31 3B 20 2E 4E 45 54 20 43 4C 52 20 32 2E 30 2E 35 30 37 32 37 2E 34 32 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [MAL_Emdivi_Gen3]]
signature = 5C 4D 6F 7A 69 6C 6C 61 5C 46 69 72 65 66 6F 78 5C 50 72 6F 66 69 6C 65 73 5C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [MAL_Emdivi_Gen3]]
signature = 5C 61 75 74 6F 2E 63 66 67
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [MAL_LNX_CamaroDragon_HorseShell_Oct23]]
signature = 2A 2A 2A 2A 2A 72 65 63 76 20 4E 45 54 5F 52 45 51 5F 48 4F 52 53 45 5F 53 48 45 4C 4C 20 52 45 51 5F 43 4F 4E 4E 45 43 54 5F 50 4F 52 54 2A 2A 2A 2A 2A
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [MAL_LNX_CamaroDragon_HorseShell_Oct23]]
signature = 65 63 68 6F 20 22 73 74 61 72 74 20 73 68 65 6C 6C 20 27 25 73 27 20 66 61 69 6C 65 64 21 22 20 3E 20 2E 72 65 6D 6F 74 65 5F 73 68 65 6C 6C 2E 6C 6F 67
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [MAL_LNX_CamaroDragon_HorseShell_Oct23]]
signature = 6D 2E 63 72 65 6D 65 73 73 61 67 65 2E 63 6F 6D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [MAL_Msil_Net_NixImports_Loader]]
signature = 20 F0 C7 FF 80 20 83 BF 7F 1F 14 14
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[MSI [MAL_Msil_Net_NixImports_Loader]]
signature = C2 95 C2 97 C2 B2 C2 92 C2 82 C2 82 C2 8E C2 82 C2 82 C2 82 C2 82 C2 86 C2 82
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[MSI [MAL_Nitol_Malware_Jan19_1]]
signature = 00 25 75 20 25 73 00 00 00 30 2E 30 2E 30 2E 30 00 25 75 20 4D 42 00 00 00 25 64 2A 25 75 25 73 00 7E 4D 48 7A
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [MAL_Nitol_Malware_Jan19_1]]
signature = 2E 68 74 6D 47 45 54 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [MAL_Nitol_Malware_Jan19_1]]
signature = 47 45 54 20 5E 26 26 25 24 25 24 5E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [MSIL_SUSP_OBFUSC_XorStringsNet]]
signature = 06 1E 58 07 8E 69 FE 17
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [MSIL_SUSP_OBFUSC_XorStringsNet]]
signature = 5F 43 6F 72 44 6C 6C 4D 61 69 6E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [MSIL_SUSP_OBFUSC_XorStringsNet]]
signature = 5F 43 6F 72 45 78 65 4D 61 69 6E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Msfpayloads_msf_5]]
signature = 43 6F 70 79 72 69 67 68 74 20 32 30 30 39 20 54 68 65 20 41 70 61 63 68 65 20 53 6F 66 74 77 61 72 65 20 46 6F 75 6E 64 61 74 69 6F 6E 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Msfpayloads_msf_5]]
signature = 72 65 71 75 69 72 65 64 20 74 6F 20 69 6E 73 74 61 6C 6C 20 46 6F 6F 62 61 72 20 31 2E 30 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Msfpayloads_msf_5]]
signature = 7B 35 30 46 33 36 44 38 39 2D 35 39 41 38 2D 34 41 34 30 2D 39 36 38 39 2D 38 37 39 32 30 32 39 31 31 33 41 43 7D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Msfpayloads_msf_ref]]
signature = 3D 20 28 5B 41 70 70 44 6F 6D 61 69 6E 5D 3A 3A 43 75 72 72 65 6E 74 44 6F 6D 61 69 6E 2E 47 65 74 41 73 73 65 6D 62 6C 69 65 73 28 29 20 7C 20 57 68 65 72 65 2D 4F 62 6A 65 63 74 20 7B 20 24 5F 2E 47 6C 6F 62 61 6C 41 73 73 65 6D 62 6C 79 43 61 63 68 65 20 2D 41 6E 64 20 24 5F 2E 4C 6F 63 61 74 69 6F 6E 2E 53 70 6C 69 74 28 27 5C 5C 27 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Msfpayloads_msf_ref]]
signature = 47 65 74 4D 65 74 68 6F 64 28 27 47 65 74 50 72 6F 63 41 64 64 72 65 73 73 27 29 2E 49 6E 76 6F 6B 65 28 24 6E 75 6C 6C 2C 20 40 28 5B 53 79 73 74 65 6D 2E 52 75 6E 74 69 6D 65 2E 49 6E 74 65 72 6F 70 53 65 72 76 69 63 65 73 2E 48 61 6E 64 6C 65 52 65 66 5D 28 4E 65 77 2D 4F 62 6A 65 63 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Msfpayloads_msf_ref]]
signature = 6B 65 72 6E 65 6C 33 32 2E 64 6C 6C 20 57 61 69 74 46 6F 72 53 69 6E 67 6C 65 4F 62 6A 65 63 74 29 2C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [NEWSREELS_APT1]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 3B 20 4D 53 49 45 20 37 2E 30 29
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [NEWSREELS_APT1]]
signature = 64 6F 77 6E 6C 6F 61 64 20 6F 6B 21
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [NEWSREELS_APT1]]
signature = 6E 61 6D 65 3D 25 73 26 75 73 65 72 69 64 3D 25 30 34 64 26 6F 74 68 65 72 3D 25 63 25 73
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [PittyTiger]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 36 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 3B 20 53 56 31 29
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [PittyTiger]]
signature = 74 72 6A 3A 48 54 4D 4C 20 45 72 72 2E
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [PittyTiger]]
signature = 74 72 6A 3A 77 6F 72 6B 46 75 6E 63 20 73 74 61 72 74 2E
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [PlugX_J16_Gen]]
signature = 25 57 49 4E 44 49 52 25 5C 53 59 53 54 45 4D 33 32 5C 53 45 52 56 49 43 45 53 2E 45 58 45
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [PlugX_J16_Gen]]
signature = 50 72 6F 74 6F 63 6F 6C 3A 5B 25 34 73 5D 2C 20 48 6F 73 74 3A 20 5B 25 73 3A 25 64 5D 2C 20 50 72 6F 78 79 3A 20 5B 25 64 3A 25 73 3A 25 64 3A 25 73 3A 25 73 5D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [PlugX_J16_Gen]]
signature = 5C 5C 2E 5C 50 49 50 45 5C 52 55 4E 5F 41 53 5F 55 53 45 52 28 25 64 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [PowerShell_Susp_Parameter_Combo]]
signature = 20 2D 45 6E 63 6F 64 65 64 43 6F 6D 6D 61 6E 64 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [PowerShell_Susp_Parameter_Combo]]
signature = 20 2D 77 20 68 69 64 64 65 6E 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [PowerShell_Susp_Parameter_Combo]]
signature = 20 2F 45 6E 63 6F 64 65 64 43 6F 6D 6D 61 6E 64 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [RUAG_APT_Malware_Gen2]]
signature = 41 53 5F 43 55 52 5F 55 53 45 52 3A 4F 70 65 6E 50 72 6F 63 65 73 73 54 6F 6B 65 6E 28 29 3A 25 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [RUAG_APT_Malware_Gen2]]
signature = 4C 7C 2D 31 7C 41 53 5F 43 55 52 5F 55 53 45 52 3A 4C 6F 67 6F 6E 55 73 65 72 28 29 3A 25 64 2C 20 25 73 7C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [RUAG_APT_Malware_Gen2]]
signature = 4C 7C 2D 31 7C 74 72 79 20 74 6F 20 72 75 6E 20 64 6C 6C 20 25 73 20 77 69 74 68 20 75 73 65 72 20 70 72 69 76 7C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Rehashed_RAT_1]]
signature = 43 3A 5C 55 73 65 72 73 5C 68 6F 6F 67 6C 65 31 36 38 5C 44 65 73 6B 74 6F 70 5C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Rehashed_RAT_1]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 20 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 38 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 31 3B 20 57 4F 57 36 34 3B 20 54 72 69 64 65 6E 74 2F 34 2E 30 3B 20 53 4C 43 43 32 3B 20 2E 4E 45 54 20 43 4C 52 20 32 2E 30 2E 35 30 37 32 37 3B 20 2E 4E 45 54 20 43 4C 52 20 33 2E 35 2E 33 30 37 32 39
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Rehashed_RAT_1]]
signature = 5C 4E 65 77 43 6F 72 65 43 74 72 6C 30 38 5C 52 65 6C 65 61 73 65 5C 4E 65 77 43 6F 72 65 43 74 72 6C 30 38 2E 70 64 62
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Rehashed_RAT_2]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 20 4D 6F 7A 69 6C 6C 61 2F 35 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 38 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 36 2E 31 3B 20 57 4F 57 36 34 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Rehashed_RAT_2]]
signature = 64 61 6C 61 74 2E 64 75 6C 69 63 68 6F 76 69 65 74 6E 61 6D 2E 6E 65 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Rehashed_RAT_2]]
signature = 77 65 62 2E 54 68 6F 69 74 69 65 74 76 69 65 74 6E 61 6D 2E 6F 72 67
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SEASALT_APT1]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 20 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 35 2E 30 30 3B 20 57 69 6E 64 6F 77 73 20 39 38 29 20 4B 53 4D 4D
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [SNOWGLOBE_Babar_Malware]]
signature = 21 21 21 45 58 54 52 41 43 54 20 45 52 52 4F 52 21 21 21 46 69 6C 65 20 44 6F 65 73 20 4E 6F 74 20 45 78 69 73 74 73 2D 2D 3E 5B 25 73 5D
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [SNOWGLOBE_Babar_Malware]]
signature = 2F 73 20 2F 6E 20 25 73 20 22 25 73 22
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [SNOWGLOBE_Babar_Malware]]
signature = 45 78 65 63 51 75 65 72 79 46 61 69 6C 6C 65 64 21
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SNOWGLOBE_Babar_Malware]]
signature = 4E 42 4F 54 5F 43 4F 4D 4D 41 4E 44 5F 4C 49 4E 45
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [SNOWGLOBE_Babar_Malware]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 20 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 20 36 2E 30 3B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SNOWGLOBE_Babar_Malware]]
signature = 61 64 6D 69 6E 5C 44 65 73 6B 74 6F 70 5C 42 61 62 61 72 36 34 5C 42 61 62 61 72 36 34 5C 6F 62 6A 5C 44 6C 6C 57 72 61 70 70 65 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_3CX_MSI_Signed_Binary_Mar23_1]]
signature = 1B 66 11 DF 9C 9A 4D 6E CC 8E D5 0C 9B 91 78 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_3CX_MSI_Signed_Binary_Mar23_1]]
signature = 33 43 58 20 4C 74 64 31
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_3CX_MSI_Signed_Binary_Mar23_1]]
signature = 84 10 0C 00 00 00 00 00 C0 00 00 00 00 00 00 46
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_EXPL_Cleo_Exploitation_Log_Indicators_Dec24_2]]
signature = 3C 43 6F 6D 6D 61 6E 64 20 74 65 78 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_EXPL_Cleo_Exploitation_Log_Indicators_Dec24_2]]
signature = 3C 4D 61 72 6B 20 64 61 74 65 3D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_EXPL_Cleo_Exploitation_Log_Indicators_Dec24_2]]
signature = 3C 54 68 72 65 61 64 20 74 79 70 65 3D 22 41 75 74 6F 52 75 6E 22 20 61 63 74 69 6F 6E 3D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_EXPL_Cleo_Exploitation_XML_Indicators_Dec24_2]]
signature = 3C 3F 78 6D 6C 20 76 65 72 73 69 6F 6E 3D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_EXPL_Cleo_Exploitation_XML_Indicators_Dec24_2]]
signature = 3C 41 63 74 69 6F 6E 20 61 63 74 69 6F 6E 74 79 70 65 3D 22 43 6F 6D 6D 61 6E 64 73 22
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_EXPL_Cleo_Exploitation_XML_Indicators_Dec24_2]]
signature = 3C 52 75 6E 6E 69 6E 67 6C 6F 63 61 6C 72 65 71 75 69 72 65 64 3E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_NET_Msil_Suspicious_Use_StrReverse]]
signature = 2C 20 50 75 62 6C 69 63 4B 65 79 54 6F 6B 65 6E 3D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_NET_Msil_Suspicious_Use_StrReverse]]
signature = 2E 4E 45 54 46 72 61 6D 65 77 6F 72 6B 2C 56 65 72 73 69 6F 6E 3D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_ScreenConnect_Exploitation_Artefacts_Feb24]]
signature = 2D 63 20 66 6F 72 65 61 63 68 20 28 24 64 69 73 6B 20 69 6E 20 47 65 74 2D 57 6D 69 4F 62 6A 65 63 74 20 57 69 6E 33 32 5F 4C 6F 67 69 63 61 6C 64 69 73 6B 29 7B 41 64 64 2D 4D 70 50 72 65 66 65 72 65 6E 63 65 20 2D 45 78 63 6C 75 73 69 6F 6E 50 61 74 68 20 24 64 69 73 6B 2E 64 65 76 69 63 65 69 64 7D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_ScreenConnect_Exploitation_Artefacts_Feb24]]
signature = 2E 6D 73 69 20 63 3A 5C 6D 70 79 75 74 64 2E 6D 73 69
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [SUSP_ScreenConnect_Exploitation_Artefacts_Feb24]]
signature = 2F 4D 79 55 73 65 72 4E 61 6D 65 5F 24 65 6E 76 3A 55 73 65 72 4E 61 6D 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [ShellCrew_StreamEx_1_msi]]
signature = 6D 73 69 2E 64 6C 6C 2E 65 6E 67
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Suspicious_PowerShell_WebDownload_1]]
signature = 53 79 73 74 65 6D 2E 4E 65 74 2E 57 65 62 43 6C 69 65 6E 74 29 2E 44 6F 77 6E 6C 6F 61 64 53 74 72 69 6E 67 28 22 68 74 74 70
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Suspicious_PowerShell_WebDownload_1]]
signature = 53 79 73 74 65 6D 2E 4E 65 74 2E 57 65 62 43 6C 69 65 6E 74 29 2E 44 6F 77 6E 6C 6F 61 64 53 74 72 69 6E 67 28 27 68 74 74 70
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Suspicious_PowerShell_WebDownload_1]]
signature = 73 79 73 74 65 6D 2E 6E 65 74 2E 77 65 62 63 6C 69 65 6E 74 29 2E 64 6F 77 6E 6C 6F 61 64 66 69 6C 65 28 27 68 74 74 70
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Tools_unknown]]
signature = 46 61 69 6C 65 64 20 74 6F 20 63 6C 65 61 72 20 74 61 62 20 63 6F 6E 74 72 6F 6C 20 46 61 69 6C 65 64 20 74 6F 20 64 65 6C 65 74 65 20 74 61 62 20 61 74 20 69 6E 64 65 78 20 25 64 22 46 61 69 6C 65 64 20 74 6F 20 72 65 74 72 69 65 76 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Tools_unknown]]
signature = 47 45 54 20 2F 6F 6B 2E 61 73 70 3F 69 64 3D 31 5F 5F 73 71 6C 5F 5F 20 48 54 54 50 2F 31 2E 31
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Tools_unknown]]
signature = 4E 6F 20 64 61 74 61 20 74 6F 20 72 65 61 64 2E 24 43 61 6E 20 6E 6F 74 20 62 69 6E 64 20 69 6E 20 70 6F 72 74 20 72 61 6E 67 65 20 28 25 64 20 2D 20 25 64 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Trj_Ponmocup_Downloader]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 37 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 32 3B 20 53 56 31 29
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Trj_Ponmocup_Downloader]]
signature = 77 77 77 2E 74 68 65 70 69 72 61 74 65 62 61 79 2E 6F 72 67
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Turla_APT_Malware_Gen2]]
signature = 49 6E 74 65 72 6E 61 6C 20 63 6F 6D 6D 61 6E 64 20 6E 6F 74 20 73 75 70 70 6F 72 74 20 3D 28 28
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Turla_APT_Malware_Gen2]]
signature = 4C 7C 2D 31 7C 41 53 5F 43 55 52 5F 55 53 45 52 3A 4F 70 65 6E 50 72 6F 63 65 73 73 54 6F 6B 65 6E 28 29 3A 25 64 2C 20 25 73 7C
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Turla_APT_Malware_Gen2]]
signature = 4C 7C 2D 31 7C 43 72 65 61 74 65 50 72 6F 63 65 73 73 41 73 55 73 65 72 28 29 3A 25 64 2C 20 25 73 7C
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Turla_APT_Malware_Gen3]]
signature = 4F 50 45 52 7C 57 72 6F 6E 67 20 63 6F 6E 66 69 67 3A 20 65 6D 70 74 79 20 61 64 64 72 65 73 73 7C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Turla_APT_Malware_Gen3]]
signature = 4F 50 45 52 7C 57 72 6F 6E 67 20 63 6F 6E 66 69 67 3A 20 6E 6F 20 6C 61 73 74 63 6F 6E 6E 65 63 74 7C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Turla_APT_Malware_Gen3]]
signature = 4F 50 45 52 7C 57 72 6F 6E 67 20 63 6F 6E 66 69 67 3A 20 6E 6F 20 70 6F 72 74 7C
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Turla_APT_Malware_Gen3]]
signature = 54 72 61 6E 73 20 74 61 73 6B 20 25 64 20 6F 62 6A 20 25 73 20 41 43 54 49 56 45 20 66 61 69 6C 20 72 6F 62 6A 20 25 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Turla_APT_Malware_Gen3]]
signature = 57 61 69 74 4D 75 74 65 78 20 41 62 61 6E 64 6F 6E 65 64 20 25 70
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Turla_APT_Malware_Gen3]]
signature = 5C 5C 2E 5C 70 69 70 65 5C 73 64 6C 72 70 63
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Turla_APT_srsvc]]
signature = 6D 73 69 6D 67 68 6C 70 2E 64 6C 6C
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Unit78020_Malware_1]]
signature = 25 50 72 6F 67 72 61 6D 46 69 6C 65 73 25 5C 49 6E 74 65 72 6E 65 74 20 45 78 70 6C 6F 72 65 72 5C 69 65 78 70 6C 6F 72 65 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Unit78020_Malware_1]]
signature = 31 32 37 2E 30 2E 30 2E 31 3A 38 30 38 30
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Unit78020_Malware_1]]
signature = 4E 4F 4B 49 41 4E 39 35 2F 57 45 42
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Unit78020_Malware_1]]
signature = 6D 73 68 74 6D 6C 2E 64 61 74
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Unit78020_Malware_1]]
signature = 6D 73 69 63 74 6C 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Unit78020_Malware_Gen1]]
signature = 67 72 65 65 6E 73 6B 79 32 37 2E 76 63 69 70 2E 6E 65 74
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Unit78020_Malware_Gen1]]
signature = 67 72 65 65 6E 73 6B 79 32 37 2E 76 69 63 70 2E 6E 65 74 2E 61 73
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Unit78020_Malware_Gen1]]
signature = 73 65 72 63 68 2E 76 69 63 70 2E 6E 65 74
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [Waterbear_4_Jun17]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 20 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 36 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 3B 29
ep_only = false
; src=dennislee928/firmware-research-demo

[MSI [Waterbear_4_Jun17]]
signature = 57 69 6E 69 6E 65 74 2E 64 6C 6C 20 49 6E 74 65 72 6E 65 74 4F 70 65 6E 41 20 49 6E 74 65 72 6E 65 74 43 6F 6E 6E 65 63 74 41 20 48 74 74 70 4F 70 65 6E 52 65 71 75 65 73 74 41 20 48 74 74 70 53 65 6E 64 52 65 71 75 65 73 74 41 20 48 74 74 70 51 75 65 72 79 49 6E 66 6F 41 20 49 6E 74 65 72 6E 65 74 52 65 61 64 46 69 6C 65 20 49 6E 74 65 72 6E 65 74 43 6C 6F 73 65 48 61 6E 64 6C 65
ep_only = false
; src=dennislee928/firmware-research-demo

[MSI [Waterbear_4_Jun17]]
signature = 72 65 61 64 20 66 72 6F 6D 20 70 69 70 65 3A 25 73
ep_only = false
; src=dennislee928/firmware-research-demo

[MSI [WebCrack4_RouterPasswordCracking]]
signature = 55 73 65 72 6E 61 6D 65 3A 20 22 25 73 22 2C 20 50 61 73 73 77 6F 72 64 3A 20 22 25 73 22 2C 20 52 65 6D 61 72 6B 73 3A 20 22 25 73 22
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [WebCrack4_RouterPasswordCracking]]
signature = 68 74 74 70 3A 2F 2F 77 77 77 2E 73 69 74 65 2E 63 6F 6D 2F 74 65 73 74 2E 64 6C 6C 3F 75 73 65 72 3D 25 55 53 45 52 4E 41 4D 45 26 70 61 73 73 3D 25 50 41 53 53 57 4F 52 44
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [WebCrack4_RouterPasswordCracking]]
signature = 75 73 65 72 3A 22 25 73 22 20 70 61 73 73 3A 20 22 25 73 22 20 72 65 73 75 6C 74 3D 22 25 73 22
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Zeus_Panda]]
signature = 2F 63 20 73 74 61 72 74 20 22 22 20 22 25 73 22
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Zeus_Panda]]
signature = 53 45 52 33 32 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [Zeus_Panda]]
signature = 64 65 6C 20 2F 46 20 22 25 73 22
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [ZxShell_Related_Malware_CN_Group_Jul17_2]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 36 2E 30 3B 20 57 69 6E 64 6F 77 73 20 4E 54 20 35 2E 31 3B 20 53 56 31 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [ZxShell_Related_Malware_CN_Group_Jul17_2]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 4D 6F 7A 69 6C 6C 61 2F 35 2E 30 20 28 58 31 31 3B 20 55 3B 20 4C 69 6E 75 78 20 69 36 38 36 3B 20 65 6E 2D 55 53 3B 20 72 65 3A 31 2E 34 2E 30 29 20 47 65 63 6B 6F 2F 32 30 30 38 30 38 30 38 20 46 69 72 65 66 6F 78 2F 25 64 2E 30
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [ZxShell_Related_Malware_CN_Group_Jul17_2]]
signature = 5C 5C 25 73 5C 61 64 6D 69 6E 24 5C 67 31 66 64 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [apt_backspace]]
signature = 21 21 20 55 73 65 20 53 70 6C 69 63 65 20 53 6F 63 6B 65 74 20 21 21
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [apt_backspace]]
signature = 55 73 65 72 2D 41 67 65 6E 74 3A 20 53 4A 5A 4A 20 28 63 6F 6D 70 61 74 69 62 6C 65 3B 20 4D 53 49 45 20 36 2E 30 3B 20 57 69 6E 33 32 29
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [apt_backspace]]
signature = 67 5F 6E 41 56 3D 25 64 2C 68 57 6E 64 3A 30 78 25 58 2C 63 6C 61 73 73 4E 61 6D 65 3A 25 73 2C 54 69 74 6C 65 3A 25 73 2C 28 25 64 2C 25 64 2C 25 64 2C 25 64 29 2C 42 4F 4F 4C 3D 25 64
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [apt_duqu2_loaders]]
signature = 5C 5C 2E 5C 70 69 70 65 5C 7B 41 41 46 46 43 34 46 30 2D 45 30 34 42 2D 34 43 37 43 2D 42 34 30 41 2D 42 34 35 44 45 39 37 31 45 38 31 45 7D
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [apt_duqu2_loaders]]
signature = 5C 5C 2E 5C 70 69 70 65 5C 7B 41 42 36 31 37 32 45 44 2D 38 31 30 35 2D 34 39 39 36 2D 39 44 32 41 2D 35 39 37 42 35 46 38 32 37 35 30 31 7D
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [apt_duqu2_loaders]]
signature = 7B 41 41 46 46 43 34 46 30 2D 45 30 34 42 2D 34 43 37 43 2D 42 34 30 41 2D 42 34 35 44 45 39 37 31 45 38 31 45 7D
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [malware_sakula_memory]]
signature = 4D 6F 7A 69 6C 6C 61 2F 34 2E 30 2B 28 63 6F 6D 70 61 74 69 62 6C 65 3B 2B 4D 53 49 45 2B 38 2E 30 3B 2B 57 69 6E 64 6F 77 73 2B 4E 54 2B 35 2E 31 3B 2B 53 56 31 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [malware_sakula_memory]]
signature = 63 6D 64 2E 65 78 65 20 2F 63 20 70 69 6E 67 20 31 32 37 2E 30 2E 30 2E 31 20 26 20 64 65 6C 20 22 25 73 22
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [malware_sakula_memory]]
signature = 63 6D 64 2E 65 78 65 20 2F 63 20 72 75 6E 64 6C 6C 33 32 20 22 25 73 22 20 50 6C 61 79 20 22 25 73 22
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [malware_sakula_shellcode]]
signature = 55 89 E5 E8 00 00 00 00 58 83 C0 06 C9 C3
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [malware_sakula_shellcode]]
signature = 8B 5E 3C 8B 5C 1E 78 8B 4C 1E 20 53 8B 5C 1E 24 01 F3
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[MSI [pony]]
signature = 50 4F 53 54 20 25 73 20 48 54 54 50 2F 31 2E 30
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [pony]]
signature = 59 55 49 50 57 44 46 49 4C 45 30 59 55 49 50 4B 44 46 49 4C 45 30 59 55 49 43 52 59 50 54 45 44 30 59 55 49 31 2E 30
ep_only = false
; src=PinDemonium/PinDemonium

[MSI [pony]]
signature = 7B 25 30 38 58 2D 25 30 34 58 2D 25 30 34 58 2D 25 30 32 58 25 30 32 58 2D 25 30 32 58 25 30 32 58 25 30 32 58 25 30 32 58 25 30 32 58 25 30 32 58 7D
ep_only = false
; src=PinDemonium/PinDemonium

[MoleBox (MoleBox 2.x.x -> Mole Studio)]
signature = 60E84F000000F5A21E82216DA073F587CD56879EA8EAEBEEB399689AB4708010A0008D9DD64285C714400E27990E66B6094A0B283E87C67715CDCF35F08C48D6
; src=skylly3/CoolDumpper

[MoleBox (MoleBox V2.X -> MoleStudio.co)]
signature = E80000000060E84F0000
; src=nop-74/unpackers

[MoleBox (MoleBox V2.X -> MoleStudio.com)]
signature = 90E8??000000B8????????B8????????CB3A
; src=skylly3/CoolDumpper

[MoleBox (MoleBox v2.3 - v2.6)]
signature = E8B80000002D????40005060E803000000
; src=salmanmallah/packerscope

[NSIS (Nullsoft Install System v1.9)]
signature = 83EC0C535657FF152C81
; src=nop-74/unpackers

[NSIS (Nullsoft Install System v1.x)]
signature = 558BEC83EC2C535633F657568975DC8975F4BBA49E4000FF1560704000BFC0B2400068040100005750A3ACB24000FF154C70400056566A03566A01680000008057FF159C7040008BF883FFFF897DEC0F84C30000005656568975E4E8C1C9FFFF8B1D6870400083C40C8945E88975F06A02566AFC57FFD38945FC8D45F856508D45E46A045057FF154870400085C07507BB7C9E4000EB7A56565657FFD33975FC7E62BF74A24000B8001000003945FC7F038B45FC8D4DF856515057FF75ECFF154870400085C0745AFF75F857FF75E8E84DC9FFFF8945E88B45F82945FC83C40C3975F4751157E8D3F9FFFF85C05974068B45F08945F48B45F80145F03975
; src=nop-74/unpackers

[NSIS (Nullsoft Install System v1.x)]
signature = 83EC0C535657FF152071400005E8030000BE60FD410089442410B320FF15287040006800040000FF15287140005056FF1508714000803D60FD410022750880C302BE61FD41008A068B3DF071400084C0740F3AC3740B56FFD78BF08A0684C075F1803E00740556FFD78BF089742414803E20750756FFD78BF0EBF4803E2F
; src=nop-74/unpackers

[NSIS (Nullsoft Install System v2.0b2, v2.0b)]
signature = 83EC0C53555657FF15??7040008B35??92400005E803000089442414B320FF152C704000BF0004000068??????0057FF15????400057FF
; src=nop-74/unpackers

[NSIS (Nullsoft PIMP Install System v1.3)]
signature = 558BEC81EC????000056576A??BE????????598D
; src=nop-74/unpackers

[NSIS [SUSP_NullSoftInst_Combo_Oct20_1]]
signature = 41 70 61 63 68 65 20 53 6F 66 74 77 61 72 65 20 46 6F 75 6E 64 61 74 69 6F 6E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[NSIS [SUSP_NullSoftInst_Combo_Oct20_1]]
signature = 4D 69 63 72 6F 73 6F 66 74 20 43 6F 72 70 6F 72 61 74 69 6F 6E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[NSIS [SUSP_NullSoftInst_Combo_Oct20_1]]
signature = 53 69 6D 6F 6E 20 54 61 74 68 61 6D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[NSIS [Susp_Indicators_EXE]]
signature = 45 72 72 6F 72 21 20 42 61 64 20 74 6F 6B 65 6E 20 6F 72 20 69 6E 74 65 72 6E 61 6C 20 65 72 72 6F 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[NSIS [Susp_Indicators_EXE]]
signature = 53 6F 66 74 77 61 72 65 5C 4D 69 63 72 6F 73 6F 66 74 5C 57 69 6E 64 6F 77 73 5C 43 75 72 72 65 6E 74 56 65 72 73 69 6F 6E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[NSIS [Trj_Elex_Installer_NSIS]]
signature = b7 a2 d5 dc 0c d6 a6 3a
ep_only = false
; src=PinDemonium/PinDemonium

[NSPack (NSPack 3.x -> Liu Xing Pin)]
signature = 9C60E8000000005D83ED078D85????FFFF??38010F84??020000??00
; src=nop-74/unpackers

[NSPack (NSPack 4.1 -> Liu Xing Ping)]
signature = 9C60E8000000005DB8070000002BE88DB5????FFFF8A063C0074??8BF58DB5????FFFF8A063C01
; src=skylly3/CoolDumpper

[NSPack (NSPack v2.x - v3.x)]
signature = 9C60E8000000005D83ED078D85
; src=salmanmallah/packerscope

[NSPack (NsPacK V3.0 -> LiuXingPin)]
signature = 9C60E8000000005DB8070000002BE88DB5????????668B066683F800
; src=nop-74/unpackers

[NSPack (NsPacK V3.1 -> LiuXingPin)]
signature = 9C60E8000000005D83ED078D9D????????8A033C00
; src=nop-74/unpackers

[NSPack (NsPacK V3.3 -> LiuXingPin)]
signature = 9C60E8000000005D83ED078D85????????803800
; src=nop-74/unpackers

[NSPack (NsPacK V3.4-V3.5 -> LiuXingPin)]
signature = 9C60E8000000005D83ED078D85????????8038010F
; src=nop-74/unpackers

[NSPack (NsPacK V3.6 -> LiuXingPin)]
signature = 9C60E8000000005D83ED078D??????????8338010F84470200
; src=nop-74/unpackers

[NSPack (NsPacK V3.7 -> LiuXingPin)]
signature = 9C60E8000000005D83ED078D??????????8039010F??????00
; src=nop-74/unpackers

[NSPack (NsPack 1.4 -> Liuxingpin)]
signature = 9C60E8000000005DB8????40002D????40
; src=nop-74/unpackers

[NSPack (NsPack 1.4 by North Star (Liu Xing Ping))]
signature = 8BDF833F00750A83C704B900000000EB16B901000000033B83C3
ep_only = false
; src=nop-74/unpackers

[NSPack (NsPack 1.4 by North Star (Liu Xing Ping))]
signature = 8BDF833F00750A83C704B900000000EB16B901000000033B83C304833B00742D01138B33037B04575152
ep_only = false
; src=nop-74/unpackers

[NSPack (NsPack V1.1 -> LiuXingPin)]
signature = 9C60E8000000005DB8578440002D508440
; src=nop-74/unpackers

[NSPack (NsPack V1.4 -> LiuXingPin)]
signature = 9C60E8000000005DB8B18540002DAA8540
; src=nop-74/unpackers

[NSPack (NsPack v2.3 -> North Star (h))]
signature = 9C60E8000000005DB8070000002BE88DB5????FFFF8B0683F80074118DB5????FFFF8B0683F8010F844B020000C706010000008BD58B85????FFFF2BD08995????FFFF0195????FFFF8DB5????FFFF01168B368BFD606A40680010000068001000006A00FF95????FFFF85C00F84560300008985????FFFFE8000000005BB95403000003D95053E89D020000
ep_only = false
; src=nop-74/unpackers

[NSPack (NsPack v3.1 -> North Star (h))]
signature = 9C60E8000000005D83ED078D9D????FFFF8A033C0074108D9D????FFFF8A033C010F8442020000C603018BD52B95????FFFF8995????FFFF0195????FFFF8DB5????FFFF0116606A40680010000068001000006A00FF95????FFFF85C00F846A0300008985????FFFFE8000000005BB96803000003D95053E8B1020000618B368BFD03BD????FFFF8BDF833F00750A83C704B900000000EB16B901000000033B83C304833B00743601138B33037B0457515253FFB5????FFFFFFB5????FFFF8BD68BCF8B85????FFFF05AA050000FFD05B5A595F83F900740583C308EBC568008000006A
; src=nop-74/unpackers

[NSPack (NsPack v3.7 -> North Star (h))]
signature = 9C60E8000000005D83ED078D8D??????FF8039010F8442020000C601018BC52B85??????FF8985??????FF0185??????FF8DB5??????FF010655566A40680010000068001000006A00FF95??????FF85C00F846903
; src=nop-74/unpackers

[NSPack (nSpack V3.0 -> LiuXingPing)]
signature = 9C60E8000000005DB8070000002BE88DB5????????668B066683F80074158BF58DB5????????668B066683F8010F8442020000C606018BD5
; src=nop-74/unpackers

[NSPack (nSpack V3.1 -> LiuXingPing)]
signature = 9C60E8000000005D83ED078D9D????????8A033C0074108D9D????????8A033C010F8442020000C603018BD5
; src=nop-74/unpackers

[NSPack [NSPack_packed]]
signature = 9C 60 E8 00 00 00 00 5D B8 07 00 00 00 2B E8
ep_only = false
; src=salmanmallah/packerscope

[Nagain [HKTL_NET_GUID_Naga]]
signature = 39 39 34 32 38 37 33 32 2D 34 39 37 39 2D 34 37 62 36 2D 61 33 32 33 2D 30 62 62 37 64 36 64 30 37 63 39 35
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Nagain [HKTL_NET_GUID_Naga]]
signature = 61 32 63 39 34 38 38 66 2D 36 30 36 37 2D 34 62 31 37 2D 38 63 36 66 2D 32 64 34 36 34 65 36 35 63 35 33 35
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[NeoLite (NeoLite v1.)]
signature = 8B4424048D5424FC2305????????E8????????FF35????????50FF
; src=nop-74/unpackers

[NeoLite (NeoLite v2.0)]
signature = 8B4424042305????????50E8????????83C404FE05????????0BC0
; src=nop-74/unpackers

[NeoLite (NeoLite v2.00)]
signature = 0101010101010101010101010101010101010101019E3700000101480101016F4C0101010101010101010161
ep_only = false
; src=nop-74/unpackers

[Nuitka [SilentNet_Stage2_Nuitka_AppPyd]]
signature = 50 79 49 6E 69 74 5F 61 70 70
ep_only = false
; src=Mekverberk/silentnet-stealer-analysis

[Nuitka [SilentNet_Stage2_Nuitka_AppPyd]]
signature = 5F 5F 6E 75 69 74 6B 61 5F 76 65 72 73 69 6F 6E 5F 5F
ep_only = false
; src=Mekverberk/silentnet-stealer-analysis

[Nuitka [SilentNet_Stage2_Nuitka_AppPyd]]
signature = 61 70 70 2D 70 72 65 4C 6F 61 64
ep_only = false
; src=Mekverberk/silentnet-stealer-analysis

[Obsidium ( x86 Obsidium v1.6.xx  - Obsidium Software - sig)]
signature = EB04????????50EB03??????E812000000EB01??EB01??33C0EB02????715EEB02????EB05??????????B80B48??F7EB05??
; src=neoz/peid-rs

[Obsidium (Obsidium 1.2.0.0 -> Obsidium Softwar)]
signature = EB02????E83F1E00
; src=nop-74/unpackers

[Obsidium (Obsidium 1.3.0.17 -> Obsidium softwar)]
signature = EB02????E828000000EB04????????EB01??8B54240CEB01??8382B800000025EB02????33C0EB03??????C3EB03??????EB02????6467FF360000EB01??646789260000EB03??????EB04????????50EB04????????33C0EB02????8B00EB04????????C3EB01??E9FA000000EB03??????E8D5FFFFFFEB04????????EB02????58EB03??????EB01??64678F060000EB04????????83C404EB02????E84F2600
; src=nop-74/unpackers

[Obsidium (Obsidium 1.3.0.17 -> Obsidium software)]
signature = EB02????E828000000EB04????????EB01??8B54240CEB01??8382B800000025EB02????33C0EB03??????C3EB03??????EB02????6467FF360000EB01??646789260000EB03??????EB04????????50EB04??????
; src=skylly3/CoolDumpper

[Obsidium (Obsidium V1.2 -> Obsidium Softwar)]
signature = EB02????E8771E00
; src=nop-74/unpackers

[Obsidium (Obsidium V1.3.0.0 -> Obsidium Softwar)]
signature = EB04????????E8290000
; src=nop-74/unpackers

[Obsidium (Obsidium V1.3.5.5 -> Obsidium Software * Sign.By)]
signature = EB01??E82B000000EB03??????EB04????????8B54240CEB02????8382B800000023EB03??????33C0EB02????C3EB03??????EB02????6467FF360000EB01??646789260000EB02????EB02????50EB03??????33
; src=nop-74/unpackers

[Obsidium (Obsidium V1.3.5.7 -> Obsidium Software * Sign.By)]
signature = EB01??E8??000000EB03??????EB01??8B54240CEB02????8382B800000024EB03??????33C0EB02????C3EB02????EB01??6467FF360000EB04????????646789260000EB01??EB02????50EB03??????33C0EB01
; src=nop-74/unpackers

[Obsidium (Obsidium V1.3.6.0 -> Obsidium Software * Sign.By)]
signature = EB02????50EB01??E8??000000EB03??????EB02????8B54240CEB04????????8382B80000001FEB04????????33C0EB01??C3EB03??????EB02????33C0EB01??64FF30EB04????????648920EB03??????EB02
; src=nop-74/unpackers

[Obsidium (Obsidium V1.3.6.1 -> Obsidium Software * Sign.By)]
signature = EB04????????50EB02????E8??000000EB03??????EB02????8B54240CEB03??????8382B8000000??EB02????33C0EB03??????C3EB03??????EB01??33C0EB04????????64FF30EB04????????648920EB01??EB
; src=nop-74/unpackers

[Obsidium (Obsidium V1.3.6.3 -> Obsidium Software * Sign.By)]
signature = EB03??????50EB04????????E8??000000EB04????????EB03??????8B54240CEB03??????8382B800000026EB03??????33C0EB03??????C3EB03??????EB02????33C0EB02????64FF30EB01??648920EB01??EB
; src=nop-74/unpackers

[Obsidium (Obsidium V1.3.6.4 -> Obsidium Software * Sign.By)]
signature = EB02????50EB04????????E829000000EB01??EB01??8B54240CEB02????8382B80000001EEB04????????33C0EB04????????C3EB03??????EB02????33C0EB04????????64FF30EB02????648920EB01??EB01
; src=nop-74/unpackers

[Obsidium (Obsidium V1.4.0.16 -> Obsidium Software * Sign.B)]
signature = EB02????50EB01??E8????????EB03??????EB03??????33C0EB01??714BEB03??????EB01??33C0EB04????????64FF30EB04????????648920EB04????????EB01??8B00EB01??58EB02????C3
; src=nop-74/unpackers

[Obsidium (Obsidium v1.1.1.)]
signature = EB02????E8E71C00
; src=nop-74/unpackers

[Obsidium (Obsidium v1.2.5.0 -> Obsidium Softwar)]
signature = E80E0000008B54240C8382B80000000D33C0C36467FF3600006467892600005033C08B00C3E9FA000000E8D5FFFFFF5864678F06000083C404E82B1300
; src=nop-74/unpackers

[Obsidium (Obsidium v1.3.0.0 -> Obsidium Software (h))]
signature = EB04258034CAE829000000EB02C181EB013A8B54240CEB0232928382B800000022EB02F27F33C0EB04657E1479C3EB0405AD7F45EB0405650BE86467FF360000EB040DF6A87F646789260000EB048D68C7FBEB016B50EB038A0B9333C0EB0228B98B00EB0104C3EB0465B3540AE9FA000000EB01A2E8D5FFFFFFEB022B49EB037C3E7658EB04B8949256EB017264678F060000EB02237283C404EB02A9CBE8472600
; src=nop-74/unpackers

[Obsidium (Obsidium v1.3.0.4 -> Obsidium Software (h))]
signature = EB02????E825000000EB04????????EB01??8B54240CEB01??8382B800000023EB01??33C0EB02????C3EB02????EB04????????6467FF360000EB03??????646789260000EB02????EB01??50EB01??33C0EB01??
; src=skylly3/CoolDumpper

[Obsidium (Obsidium v1.3.0.4 -> Obsidium Software (h))]
signature = EB02????E825000000EB04????????EB01??8B54240CEB01??8382B800000023EB01??33C0EB02????C3EB02????EB04????????6467FF360000EB03??????646789260000EB02????EB01??50EB01??33C0EB01??8B00EB01??C3EB02????E9FA000000EB02????E8D5FFFFFFEB03??????EB04????????58EB02????EB04????????64678F060000EB03??????83C404EB01??E83B2600
; src=nop-74/unpackers

[Obsidium (Obsidium v1.5.7.12 Lite - sign A.S.L )]
signature = EB03A2010A50EB0482573BA3E818000000EB041A5C13A3EB0309786C33C0740481FE4488715DEB012CEB03052B52B83B48??
; src=neoz/peid-rs

[Obsidium [Obsidium_v1x]]
signature = 2E 6F 62 73 69 64 69 75 6D
ep_only = false
; src=Hackerchen716/smart-unpacker

[Obsidium [Obsidium_v1x]]
signature = EB 02 ?? ?? E8 26 00 00 00
ep_only = false
; src=Hackerchen716/smart-unpacker

[PEBundle (PEBundle v0.2 - v2.0)]
signature = 9C60E802??????33C08BC483C004938BE38B5BFC81EB????40??87DD6A0468??10????68??02????6A??FF
; src=nop-74/unpackers

[PEBundle (PEBundle v2.0b5 - v2.)]
signature = 9C60E802??????33C08BC483C004938BE38B5BFC81EB????40??87DD01AD????????01
; src=nop-74/unpackers

[PEBundle (PEBundle v2.4)]
signature = 9C60E802??????33C08BC483C004938BE38B5BFC81EB????40??87DD83
; src=nop-74/unpackers

[PECompact (PECompact 2.60 -> Jeremy Collake)]
signature = B8A8BA01015064FF35000000006489250000000033C089085045436F6D706163743200EBD6C65CD952D2105719FBE50CACCB30DCDD4FC710CB2735296D962223
; src=nop-74/unpackers

[PECompact (PECompact v0.9)]
signature = EB0668????4000C39C60BD????0000B902000000B0908DBD7A424000F3AA01ADD9434000FF
; src=nop-74/unpackers

[PECompact (PECompact v0.9)]
signature = EB0668????????C39C60BD????????B902??????B0908DBDA54F40??F3AA01AD045140??FF
; src=nop-74/unpackers

[PECompact (PECompact v0.9)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB2F8540??87DD8B85B4
; src=nop-74/unpackers

[PECompact (PECompact v0.9)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EBD78440??87DD8B855C
; src=nop-74/unpackers

[PECompact (PECompact v0.9)]
signature = EB0668????????C39C60E8????????5D555881ED????????2B85????????0185????????50B9
; src=nop-74/unpackers

[PECompact (PECompact v0.93)]
signature = EB0668????????C39C60BD????????B902??????B0908DBD666040??F3AA01ADAE6140??FFB5
; src=skylly3/CoolDumpper

[PECompact (PECompact v0.97)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB248840??87DD8B85A9
; src=nop-74/unpackers

[PECompact (PECompact v0.97)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EBA08640??87DD8B852A
; src=nop-74/unpackers

[PECompact (PECompact v0.971 - v0.97)]
signature = EB0668C39C60E85D555B81ED8B85018566C7
; src=nop-74/unpackers

[PECompact (PECompact v0.971 - v0.976)]
signature = EB0668????????C39C60E8????????5D555B81ED????????8B85????????0185????????66C785
; src=skylly3/CoolDumpper

[PECompact (PECompact v0.978.)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB498740??87DD8B85CE
; src=nop-74/unpackers

[PECompact (PECompact v0.978.)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EBD18440??87DD8B8556
; src=nop-74/unpackers

[PECompact (PECompact v1.0)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EBC48440??87DD8B8549
; src=nop-74/unpackers

[PECompact (PECompact v1.10b)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F6040??87DD8B8594
; src=nop-74/unpackers

[PECompact (PECompact v1.10b)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F6040??87DD8B85956040??0185036040??66C785??6040??9090BB
; src=nop-74/unpackers

[PECompact (PECompact v1.10b)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F6040??87DD8B859A6040??0185036040??66C785??6040??90900185926040??BB
; src=nop-74/unpackers

[PECompact (PECompact v1.10b)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F60??0087DD8B859A6040??0185036040??66C785??6040??90900185926040??BB
; src=nop-74/unpackers

[PECompact (PECompact v1.10b)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB286340??87DD8B85AD
; src=nop-74/unpackers

[PECompact (PECompact v1.2)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F7040??87DD8B85A67040??0185037040??66C785704090??9001859E7040BB??F3
; src=nop-74/unpackers

[PECompact (PECompact v1.2)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F7040??87DD8B85A67040??0185037040??66C785??7040??909001859E7040??BBF3
; src=nop-74/unpackers

[PECompact (PECompact v1.20 - v1.20.)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F7040??87DD8B859A70
; src=nop-74/unpackers

[PECompact (PECompact v1.23b3 - v1.24.)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F7040??87DD8B85A67040??0185037040??66C785704090??9001859E7040BB??D2
; src=nop-74/unpackers

[PECompact (PECompact v1.26b1 - v1.26b)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F7040??87DD8B85A67040??0185037040??66C785704090??9001859E7040BB??05
; src=nop-74/unpackers

[PECompact (PECompact v1.3)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F8040??87DD8B85A68040??0185038040??66C785008040??909001859E8040??BBE8
; src=nop-74/unpackers

[PECompact (PECompact v1.34 - v1.40b)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F8040??87DD8B85A68040??0185038040??66C785??0080??40909001859E80??40BBF8
; src=nop-74/unpackers

[PECompact (PECompact v1.4)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0FA040??87DD8B85A6A040??018503A040??66C785??A040??909001859EA040??BB60
; src=nop-74/unpackers

[PECompact (PECompact v1.40 - v1.4)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0FA040??87DD8B85A6A040??018503A040??66C785??A040??909001859EA040??BBC3
; src=nop-74/unpackers

[PECompact (PECompact v1.40 - v1.45)]
signature = EB0668????????C39C60E80200000033C08BC483C00493
; src=salmanmallah/packerscope

[PECompact (PECompact v1.40b2 - v1.40b)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0FA040??87DD8B85A6A040??018503A040??66C785??A040??909001859EA040??BB86
; src=nop-74/unpackers

[PECompact (PECompact v1.40b5 - v1.40b)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0FA040??87DD8B85A6A040??018503A040??66C785??A040??909001859EA040??BB8A
; src=nop-74/unpackers

[PECompact (PECompact v1.47 - v1.5)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0FA040??87DD8B85A6A040??018503A040??66C785??A040??909001859EA040??BB5B
; src=nop-74/unpackers

[PECompact (PECompact v1.4x)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC
; src=nop-74/unpackers

[PECompact (PECompact v1.4x+)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB
; src=skylly3/CoolDumpper

[PECompact (PECompact v1.5)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F8040??87DD8B85A28040??0185038040??66C785??8040??909001859E8040??BB2D
; src=nop-74/unpackers

[PECompact (PECompact v1.5)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB0F9040??87DD8B85A29040??0185039040??66C785??9040??909001859E9040??BB2D
; src=nop-74/unpackers

[PECompact (PECompact v1.6)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB3F904087DD8B85E69040018533904066C785904090900185DA90400185DE90400185E29040BB8B
; src=nop-74/unpackers

[PECompact (PECompact v1.6)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB3F9040??87DD8B85E69040??0185339040??66C785??9040??90900185DA9040??0185DE9040??0185E29040??BB5B
; src=nop-74/unpackers

[PECompact (PECompact v1.60 - v1.6)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB3F8040??87DD8B85D28040??0185338040??66C785??8040??90900185CE8040??BBBB
; src=nop-74/unpackers

[PECompact (PECompact v1.68 - v1.8)]
signature = EB0668????????C39C60E802??????33C08BC483C004938BE38B5BFC81EB3F904087DD8B85E69040018533904066C785904090900185DA90400185DE90400185E29040BB7B
; src=nop-74/unpackers

[PECompact (PECompact v1.8)]
signature = 33C08BC483C004938BE38B5BFC
; src=nop-74/unpackers

[PECompact (PECompact v2.)]
signature = B8????????5064FF35000000006489250000000033C089085045436F6D7061637432
; src=nop-74/unpackers

[PECompact (PECompact v2.0 beta -> Jeremy Collak)]
signature = B8????????05????????5064FF350000000064892500000000CC909090
; src=nop-74/unpackers

[PECompact (PECompact v2.0x)]
signature = B8????????5064FF35000000006489250000000033C08908
; src=skylly3/CoolDumpper

[PECompact (PECompact v2.5 Retail (Slim Loader) -> Bitsum Te)]
signature = B8??????015064FF35000000006489250000000033C089085045
ep_only = false
; src=nop-74/unpackers

[PECompact (PECompact v2.5 Retail (Slim Loader) -> Bitsum Te)]
signature = B8??????015064FF35000000006489250000000033C0890850454332
; src=nop-74/unpackers

[PECompact (PECompact v2.5 Retail -> Bitsum Technologie)]
signature = B8??????015064FF35000000006489250000000033C089085045436F6D7061637432
; src=nop-74/unpackers

[PECompact (PECompact v2.xx)]
signature = B8????????5064FF35000000006489250000000033C0890850
; src=salmanmallah/packerscope

[PECompact (PeCompact 2.53 DLL (Slim Loader) --> BitSum Tech)]
signature = B8????????5064FF35000000006489250000000033C089085045
ep_only = false
; src=nop-74/unpackers

[PECompact (PeCompact 2.53 DLL (Slim Loader) --> BitSum Tech)]
signature = B8????????5064FF35000000006489250000000033C08908504543320000080C0048E101565753558B5C241C85DB0F84AB21E8BD0EE6600D0B6B65726E6C33
; src=nop-74/unpackers

[PECompact [APT_Proxy_Malware_Packed_dev]]
signature = 5B 4C 6F 72 64 50 45 5D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[PECompact [APT_Proxy_Malware_Packed_dev]]
signature = 73 74 65 61 6D 5F 6B 65 72 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[PECompact [PECompact_v2x]]
signature = EB 06 68 ?? ?? ?? ?? C3 9C 60 E8
ep_only = false
; src=Hackerchen716/smart-unpacker

[PECompact [Radmin_Hash]]
signature = 3C 64 65 73 63 72 69 70 74 69 6F 6E 3E 49 45 42 61 72 73 3C 2F 64 65 73 63 72 69 70 74 69 6F 6E 3E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[PECompact [Radmin_Hash]]
signature = 52 61 64 6D 69 6E 20 33 2E 30 20 48 61 73 68 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[PECompact [Radmin_Hash]]
signature = 52 61 64 6D 69 6E 2C 20 52 65 6D 6F 74 65 20 41 64 6D 69 6E 69 73 74 72 61 74 6F 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[PEPack (pepack v0.99)]
signature = 60E8000000005D83ED0680BD????0000010F84????0000C685????0000018BC5
; src=skylly3/CoolDumpper

[PEPack (pepack v1.0)]
signature = 60E8000000005D83ED0680BD????0000010F84????0000C685????0000018BC52B85????000089AD????00008985????00008B85????00000385????00008985????000080BD????00000175
ep_only = false
; src=skylly3/CoolDumpper

[PEPack [CN_Tools_srss_2]]
signature = 75 73 65 64 20 70 65 70 61 63 6B 21
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[PESpin (PESPin 1.1-(��K ���ÿ�))]
signature = EB01??60E8000000008B1C2483C312812BE8B10600FE4BFD822C24??DF46000BE4749E
; src=skylly3/CoolDumpper

[PESpin (PESpin V0.1 -> cyberbob * Sign.By.fly * 20080312)]
signature = EB01??60E8000000008B1C2483C312812BE8B10600FE4BFD822C245CCB46000BE4749E7501????????????????????19770043B7F6C36BB70000F9FFE3C9C20800??????????5D33C941E217EB07
; src=nop-74/unpackers

[PESpin (PESpin V0.41 -> cyberbob * Sign.By.fly * 2008031)]
signature = EB01??60E8000000008B1C2483C312812BE8B10600FE4BFD822C2402D246000BE4749E7501????????????????????19770043B7F6C36BB70000F9FFE3C9C20800??????????5D33C941E217EB07
; src=nop-74/unpackers

[PESpin (PESpin V0.7 -> cyberbob * Sign.By.fly * 20080312)]
signature = EB01??60E8000000008B1C2483C312812BE8B10600FE4BFD822C2483D546000BE4749E7501????????????????????19770043B7F6C36BB70000F9FFE3C9C20800??????????5D33C941E217EB07
; src=nop-74/unpackers

[PESpin (PESpin V0.b -> cyberbob * Sign.By.fly * 20080312)]
signature = EB01??60E8000000008B1C2483C312812BE8B10600FE4BFD822C2472C846000BE4749E7501????????????????????19770043B7F6C36BB70000F9FFE3C9C20800??????????5D33C941E226E801000000??5A33C9
; src=nop-74/unpackers

[PESpin (PESpin V1.0 -> cyberbob * Sign.By.fly * 20080312)]
signature = EB01??60E8000000008B1C2483C312812BE8B10600FE4BFD822C24C8DC46000BE4749E7501????????????????????19770043B7F6C3??????????????C9C20800??????????5D33C941E217EB07
; src=nop-74/unpackers

[PESpin (PESpin V1.1 -> cyberbob * Sign.By.fly * 20080311)]
signature = EB01??60E8000000008B1C2483C312812BE8B10600FE4BFD822C247DDE46000BE4749E7501??817304D77AF72F817319770043B7F6C36BB70000F9FFE3C9C20800??????????5D33C941E217EB07
; src=nop-74/unpackers

[PESpin (PESpin V1.3.beta3 -> cyberbob   * Sign.By.fly * )]
signature = EB01??60E8000000008B1C2483C312812BE8B10600FE4BFD822C2471DF46000BE4749E7501C7817304D77AF72F817319770043B7F6C36BB70000F9FFE3C9C20800A3687201FF5D33C941E217EB07??EB01??EB0D??E801000000??5A83EA0BFFE2EB049AEB04??EBFB????????????????????????????????????EB02????F97208730EF983042417C3E8040000000FF57311EB069A72ED1FEB07F5720EF572F868EBEC83042407F5FF3424C3
; src=skylly3/CoolDumpper

[PESpin (PESpin V1.3.betaX -> cyberbob * Sign.By.fly * 20)]
signature = EB01??60E8000000008B1C2483C312812BE8B10600FE4BFD822C2471DF46000BE4749E7501C7817304D77AF72F817319770043B7F6C36BB70000F9FFE3C9C20800A3687201FF5D33C941E217EB07
; src=nop-74/unpackers

[PESpin (PESpin V1.304 -> cyberbob * Sign.By.fly * 200803)]
signature = EB01??60E8000000008B1C2483C312812BE8B10600FE4BFD822C2488DF46000BE4749E7501C7817304D77AF72F817319770043B7F6C36BB70000F9FFE3C9C20800A3687201FF5D33C941E217EB07??EB01??EB0D
; src=nop-74/unpackers

[PESpin (PESpin V1.32 -> cyberbob * Sign.By.fly * 2008031)]
signature = EB01??60E8000000008B1C2483C312812BE8B10600FE4BFD822C2417E646000BE4749E7501C7817304D77AF72F817319770043B7F6C36BB70000F9FFE3C9C20800A3687201FF5D33C941E217EB07??EB01??EB0DFF
; src=nop-74/unpackers

[PESpin (PESpin v0.3 (Eng) -> cyberbo)]
signature = EB016860E8000000008B1C2483C312812BE8B10600FE4BFD822C24B7CD
; src=nop-74/unpackers

[PESpin (PESpin v0.3 (Eng) -> cyberbo)]
signature = EB016860E8000000008B1C2483C312812BE8B10600FE4BFD822C24B7CD46000BE4749E7501C7817304D77AF72F817319770043B7F6C36BB70000F9FFE3C9C20800A3687201FF5D33C941E217EB07EAEB01EBEB0DFFE801000000EA5A83EA0BFFE28B95CB2C40008B423C03C28985D52C400041C1E1078B0C0103CA8B591003DA8B1B899DE92C4000538F85B62B4000BB??000000B9750A00008DBD7E2D40004F301C39FECBE2F9683C010000598DBDB6364000C00C3902E2FAE802000000FF155A8D851F535600BB54130B00D1E32BC3FFE0E80100000068E81A0000008D3428B908000000B8????????2BC983C9150FA3C80F83810000008DB40DDC2C40
; src=nop-74/unpackers

[PESpin (PESpin v1.0 -> cyberbob)]
signature = EB016860E8000000008B1C2483C312812BE8B10600FE4BFD822C24C8DC46000BE4749E
; src=nop-74/unpackers

[PESpin (pespin 1.0 ->(��K ���ÿ�))]
signature = EB01F660E8000000008B1C2483C312812BE8B10600FE4BFD822C2483D546000BE4749E7501C7817304D77AF72F817319770043B7F6C36BB70000F9FFE3C9C208
; src=skylly3/CoolDumpper

[PESpin (pespin 1.1 (LoveBoom ���ÿ�))]
signature = EB00F260E8000000008B1C2483C312812BE8B10600FE4BFD822C247DDE46000BE4749E7501C7817304D77AF72F817319770043B7F6C36BB70000F9FFE3C9C208
; src=skylly3/CoolDumpper

[PESpin (pespin 1.1 (С�� ���ÿ�))]
signature = 60E8000000005D81EDFC1D00008DB5651E0000555681C53E1E000055C3558BEC6AFF368DBB58790000812BE8B10600FE4BFDEB019F60A8B533B8405859F3FE4B
; src=skylly3/CoolDumpper

[Petite (PEtite v1.)]
signature = 669C60508BD803??6854BC????6A??FF50148B
; src=nop-74/unpackers

[Petite (PEtite v1.)]
signature = 9C60E8CA??????03??04??05??06??07
; src=nop-74/unpackers

[Petite (PEtite v1.)]
signature = ??????????669C60508BD803006854BC00006A00FF50148B
; src=nop-74/unpackers

[Petite (PEtite v1.)]
signature = ??????????669C60508D88??F0????8D900416????8BDC8BE168????????53508004240850800424
; src=nop-74/unpackers

[Petite (PEtite v2.)]
signature = B8????????669C60508BD803??6854BC????6A??FF50188BCC8DA054BC????8BC38D90E015
; src=nop-74/unpackers

[Petite (PEtite v2.)]
signature = B8????????68????????64FF35????????648925????????669C60
; src=nop-74/unpackers

[Petite (PEtite v2.)]
signature = B8????????6A??68????????64FF35????????648925????????669C60
; src=nop-74/unpackers

[Petite (Packer=Petite v2.2 Compresor www.un4seen.com/pet)]
signature = B8000004000600????00??????????0000
; src=nop-74/unpackers

[Petite (Packer=Petite v2.2 Compresor www.un4seen.com/pet)]
signature = B800?04?006?00????0???????????0000??????
; src=skylly3/CoolDumpper

[Petite (Packer=Petitev2.2Compresorwww.un4seen.com/petite)]
signature = B800?04?006?00????0??????????0000??????
; src=packing-box/peid

[Petite (Petite 1.2 -> (c)1998 Ian Luck (h))]
signature = 669C60E8CA00000003000400050006000700080009000A000B000D000F001100130017001B001F0023002B0033003B0043005300630073008300A300C300E3000201000000000000000000000000010101010202020203030303040404040505050500707001000200030004000500070009000D001100190021003100410061008100C1000101810101020103010401060108010C011001180120013001400160000000000101020203030404050506060707080809090A0A0B0B0C0C0D0D10111200080709060A050B040C030D020E010F582C08508BC88BD081C1??D2000081C2????000089208BE150812C2400??????FF30508004
; src=nop-74/unpackers

[Petite (Petite 1.2)]
signature = 669C60E8CA00000003000400050006000700080009000A000B000D000F001100130017001B001F0023002B0033003B0043005300630073008300A300C300E30002010000000000000000000000000101
ep_only = false
; src=nop-74/unpackers

[Petite (Petite 1.3 -> (c)1998 Ian Luck (h))]
signature = ????????????9C60508D8800??????8D90????00008BDC8BE1680000????53508004240850800424425080042461508004249D50800424BB833A000F84DA1400008B442418F64203807419FD807203808BF08BF8037204037A088B0AF3A583C20CFCEBD48B7A0803F88B5A0485DB7413525357030250E87B00000085C0742E5F5F585A8B4A0CC1F902F3AB8B4A0C83E103F3AA83C210EBA04552524F522100436F7272757074204461746121008B6424248B042483C4268BD06681C26D016A108BD86605660150526A008B13FF141A6AFFFF93????000056578B7C240C8B7424108B4C2414C1F902F3A58B4C241483E103F3A45F5E
; src=nop-74/unpackers

[Petite (Petite 1.4)]
signature = B800000000669C60508BD803006854BC00006A00FF50148BCC8DA054BC0000508BC38D9000160000680000000051508004240850800424425080042461508004249D50800424BB833A000F84D8140000
ep_only = false
; src=nop-74/unpackers

[Petite (Petite 2.1)]
signature = B8000000006A00680000000064FF350000000064892500000000669C60508BD803006870BC00006A00FF50188BCC8DA070BC000089612E8BC381C3FC1500006800000000515080042408508004244250
ep_only = false
; src=nop-74/unpackers

[Petite (Petite v2.2 -> www.un4seen.com/petite)]
signature = B800?04?006?00????0??????????0000
; src=packing-box/peid

[Petite (Petite v2.2)]
signature = B8????????669C60508D??????????68??????0083
; src=salmanmallah/packerscope

[Petite [APT30_Sample_29]]
signature = 4C 53 53 41 53 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Petite [APT30_Sample_29]]
signature = 53 6F 66 74 77 61 72 65 5C 4D 69 63 72 6F 73 6F 66 74 5C 46 6C 61 73 68 44 69 73 6B 49 6E 66
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Petite [APT30_Sample_29]]
signature = 5C 64 72 69 76 65 72 33 32
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Petite [ProPort_zip_Folder_ProPort]]
signature = 43 6F 6D 70 72 65 73 73 65 64 20 62 79 20 50 65 74 69 74 65 20 28 63 29 31 39 39 39 20 49 61 6E 20 4C 75 63 6B 2E
ep_only = false
; src=PinDemonium/PinDemonium

[Petite [ProPort_zip_Folder_ProPort]]
signature = 43 6F 72 72 75 70 74 20 44 61 74 61 21
ep_only = false
; src=PinDemonium/PinDemonium

[Petite [ProPort_zip_Folder_ProPort]]
signature = 4B 34 70 7E 6F 6D 6B 49 7A
ep_only = false
; src=PinDemonium/PinDemonium

[Petite [unpackme]]
signature = 43 6F 6F 6C 2E 2E 2E 2E 79 6F 75 20 6D 61 64 65 20 69 74
ep_only = false
; src=evandowning/unipacker

[PyInstaller [IronGate_PyInstaller_update_EXE]]
signature = 25 73 25 73 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[PyInstaller [IronGate_PyInstaller_update_EXE]]
signature = 62 70 79 74 68 6F 6E 32 37 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[PyInstaller [IronGate_PyInstaller_update_EXE]]
signature = 62 75 70 64 61 74 65 2E 65 78 65 2E 6D 61 6E 69 66 65 73 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[PyInstaller [SUSP_PY_PYInstaller_Swiper_Jun25]]
signature = 25 73 25 63 25 73 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[PyInstaller [SUSP_PY_PYInstaller_Swiper_Jun25]]
signature = 62 7A 6C 69 62 31 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[PyInstaller [SUSP_PY_PYInstaller_Swiper_Jun25]]
signature = 73 77 69 70 65 72 00 00 00
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[RLPack (RLPack 1.16 (LZMA compression) -> ap0x (h))]
signature = 60E8000000008B2C2483C4048DB55A0A00008D9D4002000033FFE8830100006A4068001000006800200C006A00FF95EB09000089853A0A0000EB1460FFB53A0A0000FF3437FF743704FFD36183C708833C370075E6
ep_only = false
; src=nop-74/unpackers

[RLPack (RLPack 1.16 (aPLib compression) -> ap0x (h))]
signature = 60E8000000008B2C2483C4048DB5530300008D9D0202000033FFE845010000EB0FFF743704FF3437FFD383C40883C708833C370075EB8D743704536A40680010000068????????6A00FF95E802000089854F030000
ep_only = false
; src=nop-74/unpackers

[RLPack (RLPack V1.20 Dll (LZMA 4.30) -> ap0x * Sign.By.f)]
signature = 807C2408010F85AA01000060E8000000008B2C2483C404837C242801750C8B44242489859C0C0000EB0C8B85980C000089859C0C00008DB5C40C00008D9D8204000033FF6A4068001000006800200C006A00FF952D
; src=nop-74/unpackers

[RLPack (RLPack V1.20 Dll (aPlib 0.43) -> ap0x * Sign.By.)]
signature = 807C2408010F856F01000060E8000000008B2C2483C404837C242801750C8B442424898592050000EB0C8B858E0500008985920500008DB5BA0500008D9D4104000033FFE838010000EB1B8B8592050000FF743704
; src=nop-74/unpackers

[RLPack (RLPack V1.21 (LZMA 4.30) -> ap0x * Sign.By.fly *)]
signature = 60E8000000008B2C2483C404837C242801750C8B4424248985E00C0000EB0C8B85DC0C00008985E00C0000E8870100008DB5080D00008D9DC604000033FF6A4068001000006800200C006A00FF95710C00008985D8
; src=nop-74/unpackers

[RLPack (RLPack V1.21 (aPlib 0.43) -> ap0x * Sign.By.fly )]
signature = 60E8000000008B2C2483C404837C242801750C8B4424248985D6050000EB0C8B85D20500008985D6050000E84C0100008DB5FE0500008D9D8504000033FFE877010000EB1B8B85D6050000FF743704010424FF3437
; src=nop-74/unpackers

[RLPack (RLPack V1.21 Dll (LZMA 4.30) -> ap0x * Sign.By.f)]
signature = 807C2408010F85AF01000060E8000000008B2C2483C404837C242801750C8B4424248985E00C0000EB0C8B85DC0C00008985E00C0000E8870100008DB5080D00008D9DC604000033FF6A4068001000006800200C00
; src=nop-74/unpackers

[RLPack (RLPack V1.21 Dll (aPlib 0.43) -> ap0x * Sign.By.)]
signature = 807C2408010F857401000060E8000000008B2C2483C404837C242801750C8B4424248985D6050000EB0C8B85D20500008985D6050000E84C0100008DB5FE0500008D9D8504000033FFE877010000EB1B8B85D60500
; src=nop-74/unpackers

[RLPack (RlPack BasicVersion)]
signature = 60E8000000008B2C2483C4048DB5????00008D9D????000033FFE8????0000
; src=skylly3/CoolDumpper

[SFX Archive (LHA-SFX Archive v2.05, v2.13)]
signature = EB00FCBC????8CC805????8EC0EB??????????E8????061FB430CD218BD81E3C0372??36????????33C08BF8B9
; src=nop-74/unpackers

[SFX Archive (LHA-SFX Archive v2.05, v2.13)]
signature = EBJ3FCBC????8CC805????8EC0EB??????????E8????061FB430CD218BD81E3C0372??36????????33C08BF8B9
; src=wolfram77web/app-peid

[SFX Archive (LHA-SFX Archive v2.05S, v2.54S)]
signature = EB00??????FCBC????8CC805????8EC0EB
; src=nop-74/unpackers

[SFX Archive (LHA-SFX Archive v2.05S, v2.54S)]
signature = EBJ3??????FCBC????8CC805????8EC0EB
; src=wolfram77web/app-peid

[SFX Archive (LHA-SFX Archive v2.13L)]
signature = EB00FCBC????8CC805????8EC0E8????BB????E8????061FB430CD218BD81E
; src=nop-74/unpackers

[SFX Archive (LHA-SFX Archive v2.13L)]
signature = EBJ3FCBC????8CC805????8EC0E8????BB????E8????061FB430CD218BD81E
; src=wolfram77web/app-peid

[SFX Archive (LHARC-SFX Archive v1.131c)]
signature = EB00????????244C486172??2773??534658
; src=nop-74/unpackers

[SFX Archive (LHARC-SFX Archive v1.131c)]
signature = EBJ3????????244C486172??2773??534658
; src=wolfram77web/app-peid

[SFX Archive (LHARC-SFX Archive v1.13L)]
signature = E90000FCBC????BB????E8????8CC805????8EC0B8????CD21BE????26????????26????????????ACE8
; src=nop-74/unpackers

[SFX Archive (LHARC-SFX Archive v1.13L)]
signature = E9J1J1FCBC????BB????E8????8CC805????8EC0B8????CD21BE????26????????26????????????ACE8
; src=wolfram77web/app-peid

[SFX Archive (LHICE-SFX Archive v1.13, v1.17)]
signature = EB00FCBC????BB????E8????8CC82E????????8ED88EC005????2E????????76??BB
; src=nop-74/unpackers

[SFX Archive (LHICE-SFX Archive v1.13, v1.17)]
signature = EBJ3FCBC????BB????E8????8CC82E????????8ED88EC005????2E????????76??BB
; src=wolfram77web/app-peid

[SFX Archive (Microsoft CAB SFX modul)]
signature = 558BEC83EC4456FF15??1000018BF08A063C2275148A46014684C074043C2275F4803E22750D??EB0A3C
; src=nop-74/unpackers

[SFX Archive (WinRAR 32-bit SFX Modul)]
signature = E9????000000000000909090????????????00??00
; src=nop-74/unpackers

[SFX Archive (WinZip 32-bit SFX v6.x modul)]
signature = FF15??????00B12238087402B120408038007410380874064080380075F680380074014033C9????????FF
; src=nop-74/unpackers

[SFX Archive (WinZip 32-bit SFX v8.x modul)]
signature = 53FF15??????00B3223818740380C3FE8A48014033D23ACA740A3ACB74068A480140EBF23810740140????????FF
; src=nop-74/unpackers

[SFX Archive (WinZip Self-Extractor 2.2 personal edition -> Wi)]
signature = 53FF1558704000B3223818740380C3FE4033D28A083ACA74103ACB7407408A083ACA75F5381074014052505252FF155C70400050E815FBFFFF50FF158C704000
; src=nop-74/unpackers

[SFX Archive [Codoso_PlugX_3]]
signature = 43 61 6E 6E 6F 74 20 63 72 65 61 74 65 20 66 6F 6C 64 65 72 20 25 73 44 43 52 43 20 66 61 69 6C 65 64 20 69 6E 20 74 68 65 20 65 6E 63 72 79 70 74 65 64 20 66 69 6C 65 20 25 73 2E 20 43 6F 72 72 75 70 74 20 66 69 6C 65 20 6F 72 20 77 72 6F 6E 67 20 70 61 73 73 77 6F 72 64 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Codoso_PlugX_3]]
signature = 4D 63 41 6C 74 4C 69 62 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Codoso_PlugX_3]]
signature = 57 69 6E 52 41 52 20 73 65 6C 66 2D 65 78 74 72 61 63 74 69 6E 67 20 61 72 63 68 69 76 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Dos_NtGod]]
signature = 4E 74 47 6F 64 4D 6F 64 65 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Dos_NtGod]]
signature = 5C 74 65 6D 70 5C 4E 74 47 6F 64 4D 6F 64 65 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Dos_NtGod]]
signature = 6E 74 67 6F 64 2E 62 61 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Emdivi_SFX]]
signature = 26 45 6E 74 65 72 20 70 61 73 73 77 6F 72 64 20 66 6F 72 20 74 68 65 20 65 6E 63 72 79 70 74 65 64 20 66 69 6C 65 3A
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Emdivi_SFX]]
signature = 3B 54 68 65 20 63 6F 6D 6D 65 6E 74 20 62 65 6C 6F 77 20 63 6F 6E 74 61 69 6E 73 20 53 46 58 20 73 63 72 69 70 74 20 63 6F 6D 6D 61 6E 64 73
ep_only = false
; src=PinDemonium/PinDemonium

[SFX Archive [Emdivi_SFX]]
signature = 50 61 74 68 3D 25 74 65 6D 70 25
ep_only = false
; src=PinDemonium/PinDemonium

[SFX Archive [Emdivi_SFX]]
signature = 53 65 74 75 70 3D 6C 65 61 73 73 6E 70 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Emdivi_SFX]]
signature = 53 65 74 75 70 3D 75 6E 73 65 63 65 73 73 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Foudre_Backdoor_SFX]]
signature = 6D 61 69 6E 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [MAL_Malware_Imphash_Mar23_1]]
signature = 57 69 6E 33 32 20 43 61 62 69 6E 65 74 20 53 65 6C 66 2D 45 78 74 72 61 63 74 6F 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Malicious_SFX2]]
signature = 45 78 74 72 61 63 74 69 6E 67 20 66 69 6C 65 73 20 74 6F 20 25 73 20 66 6F 6C 64 65 72 24 45 78 74 72 61 63 74 69 6E 67 20 66 69 6C 65 73 20 74 6F 20 74 65 6D 70 6F 72 61 72 79 20 66 6F 6C 64 65 72
ep_only = false
; src=PinDemonium/PinDemonium

[SFX Archive [Malicious_SFX2]]
signature = 61 64 6F 62 65 2E 65 78 65
ep_only = false
; src=PinDemonium/PinDemonium

[SFX Archive [Molerats_Jul17_Sample_1]]
signature = 46 6F 6C 64 65 72 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Molerats_Jul17_Sample_1]]
signature = 4E 6F 74 65 70 61 64 2B 2B 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Molerats_Jul17_Sample_1]]
signature = 65 7A 45 78 4F 44 41 30 59 32 55 30 4C 54 6B 7A 4D 47 45 74 4E 47 49 77 4F 53 31 69 5A 6A 63 77 4C 54 6C 6D 4D 57 45 35 4E 57 51 77 5A 44 63 77 5A 48 30 73 49 45 4E 31 62 48 52 31 63 6D 55 39 62 6D 56 31 64 48 4A 68 62 43 77 67 55 48 56 69 62 47 6C 6A 53 32 56 35 56 47 39 72 5A 57 34 39 4D 32 55 31 4E 6A 4D 31 4D 44 59 35 4D 32 59 33 4D 7A 55 31 5A 51 3D 3D 2C 5B 7A 5D 7B 63 30 30
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [PP_CN_APT_ZeroT_6]]
signature = 5C 73 66 78 72 61 72 33 32 5C 52 65 6C 65 61 73 65 5C 73 66 78 72 61 72 2E 70 64 62
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [PP_CN_APT_ZeroT_6]]
signature = 6A 47 65 74 67 51 7C 30 68 39 3D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [Petya_Ransomware]]
signature = 3C 21 2D 2D 54 68 65 20 49 44 20 62 65 6C 6F 77 20 69 6E 64 69 63 61 74 65 73 20 61 70 70 6C 69 63 61 74 69 6F 6E 20 73 75 70 70 6F 72 74 20 66 6F 72 20 57 69 6E 64 6F 77 73 20 31 30 20 2D 2D 3E
ep_only = false
; src=PinDemonium/PinDemonium

[SFX Archive [Petya_Ransomware]]
signature = 3C 64 65 73 63 72 69 70 74 69 6F 6E 3E 57 69 6E 52 41 52 20 53 46 58 20 6D 6F 64 75 6C 65 3C 2F 64 65 73 63 72 69 70 74 69 6F 6E 3E
ep_only = false
; src=PinDemonium/PinDemonium

[SFX Archive [Petya_Ransomware]]
signature = 42 58 2D 50 72 6F 78 79 2D 4D 61 6E 75 61 6C 2D 41 75 74 68
ep_only = false
; src=PinDemonium/PinDemonium

[SFX Archive [SFXRAR_Acrotray]]
signature = 43 72 79 70 74 55 6E 70 72 6F 74 65 63 74 4D 65 6D 6F 72 79 20 66 61 69 6C 65 64
ep_only = false
; src=PinDemonium/PinDemonium

[SFX Archive [SFXRAR_Acrotray]]
signature = 61 63 72 6F 74 72 61 79 2E 65 78 65
ep_only = false
; src=PinDemonium/PinDemonium

[SFX Archive [SFXRAR_Acrotray]]
signature = 77 69 6E 72 61 72 73 66 78 6D 61 70 70 69 6E 67 66 69 6C 65 2E 74 6D 70
ep_only = false
; src=PinDemonium/PinDemonium

[SFX Archive [SUSP_AdobePDF_SFX_Bitmap_Combo_Executable]]
signature = 28 66 27 00 60 00 00 00 80 00 00 00 80 80 80 00 C0 C0 C0 00 FF FF FF 00 FF FF FF 00 FF FF FF 00 FF FF FF 00 FF FF FF 00 FF FF FF 00 FF FF FF 00 FF FF FF 00 FF FF FF 00 5D 33 00 00 5D 33 00 00 5D 33 00 00 5D 33 00 00 5D 33 00 00 5D 33 00 00 5D 33 00 00 5D 33 00 00 5D 33 00 00 5D 33 00 00
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [SUSP_AdobePDF_SFX_Bitmap_Combo_Executable]]
signature = FF 00 CC FF FF 00 99 FF FF 00 66 FF FF 00 33 FF FF 80 00 FF FF 80 FF CC FF 80 CC CC FF C0 99 CC FF 80 66 CC FF 00 33 CC FF 00 00 CC FF 00 FF 99 FF FF CC 99 FF FF 99 99 FF FF 66 99 FF FF 33 99 FF 08 00 99 FF 88 FF 66 FF 88 CC 66 FF 88 99 66 FF 88 66 66 FF 88 33 66 FF 05 00 66 FF 55 FF 33 FF 55 CC 33 FF 55 99 33 FF 55 66 33 FF 58 33 33 FF 01 00 33 FF 99 FF 00 FF 99 CC 00 FF 99 99 00 FF 99 66 00 FF 58 33 00 FF 01 00 00 FF 99 FF FF CC 99 CC FF CC 99 99 FF CC 99 66 FF CC 58 33 FF CC 01 00 FF CC FF FF CC CC FF CC CC CC FF 99 CC CC FF 66 CC CC 58 33 CC CC 01 00 CC CC FF FF 99
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [SUSP_LNK_File_AppData_Roaming]]
signature = 00 2E 00 65 00 78 00 65 00 2E 00 43 00 3A 00 5C 00 55 00 73 00 65 00 72 00 73 00 5C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [SUSP_LNK_File_AppData_Roaming]]
signature = 22 63 22 20 26 20 22 72 22 20 26 20 22 69 22 20 26 20 22 70 22 20 26 20 22 74 22
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [SUSP_LNK_File_AppData_Roaming]]
signature = 2E 2E 5C 2E 2E 5C 2E 2E 5C 2E 2E 5C 2E 2E 5C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [SUSP_Microsoft_7z_SFX_Combo]]
signature = 00 4C 00 65 00 67 00 61 00 6C 00 43 00 6F 00 70 00 79 00 72 00 69 00 67 00 68 00 74 00 00 00 A9 00 20 00 4D 00 69 00 63 00 72 00 6F 00 73 00 6F 00 66 00 74 00 20 00 43 00 6F 00 72 00 70 00 6F 00 72 00 61 00 74 00 69 00 6F 00 6E 00 2E 00 20 00 41 00 6C 00 6C 00 20 00 72 00 69 00 67 00 68 00 74 00 73 00 20 00 72 00 65 00 73 00 65 00 72 00 76 00 65 00 64 00 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [SUSP_Microsoft_7z_SFX_Combo]]
signature = 37 5A 53 66 78 25 30 33 78 2E 63 6D 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [SUSP_Microsoft_7z_SFX_Combo]]
signature = 37 7A 20 53 46 58 3A 20 65 72 72 6F 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [SUSP_SFX_RunProgram_WScript]]
signature = 52 75 6E 50 72 6F 67 72 61 6D 3D 22 77 73 63 72 69 70 74 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [TA459_Malware_May17_2]]
signature = 4D 63 75 74 69 6C 2E 64 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [TA459_Malware_May17_2]]
signature = 53 6F 66 74 77 61 72 65 5C 57 69 6E 52 41 52 20 53 46 58
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SFX Archive [TA459_Malware_May17_2]]
signature = 6D 63 75 74 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[SVKP (SVKP v1.42 -> Pavol Cerven (h))]
signature = 60E8000000005D81ED06000000EB05B849DCEC0064A023000000EB03C784E884C0EB03C784E97567B9490000008DB5C50200005680064446E2FA8B8DC10200005E55516A0056FF952D670000595D4085C0753C803E
; src=nop-74/unpackers

[SVKP (SVKP v1.43 -> Pavol Cerven (h))]
signature = 60E8000000005D81ED06000000EB05B849DCCE0564A023000000EB03C784E884C0EB03C784E97567B9490000008DB5C50200005680064446E2FA8B8DC10200005E55516A0056FF952D670000595D4085C0753C803E
; src=nop-74/unpackers

[StarForce (StarForce -> Protection Technology)]
signature = 68????????FF25????????0000000000????????00000000????????????????00000000????????00000000????????????????00000000????????00000000????????????????00000000????????00000000
; src=nop-74/unpackers

[StarForce (StarForce Protection Driver -> Protection Techno)]
signature = 5768??0D01006800????00E850??FFFF68??????0068??????0068??????0068??????0068
; src=nop-74/unpackers

[StarForce (StarForce V1.X-V5.X -> StarForce Copy Protection)]
signature = 68??????????25????????0000000000
; src=nop-74/unpackers

[StarForce (StarForce V3.4.77.2 -> StarForce Copy Protection)]
signature = 68????????FF25????????0200000000
; src=skylly3/CoolDumpper

[StarForce (StarForce V3.X -> StarForce Copy Protection Syst)]
signature = 68????????FF25????????00000000
; src=nop-74/unpackers

[StarForce (StarForce V3.X DLL -> StarForce Copy Protection )]
signature = E8????????0000000000
; src=nop-74/unpackers

[Themida (Themida -> Oreans Technologies 200)]
signature = B800000000600BC07458E8000000005805430000008038E9750361EB35
; src=nop-74/unpackers

[Themida (Themida -> Oreans Technologies 2004)]
signature = B800000000600BC07458E800000000580543000000
; src=nop-74/unpackers

[Themida (Themida 1.2.0.1 (compressed) -> Oreans Technolog)]
signature = B80000????600BC07458E8000000005805430000008038E9750361EB35E800000000582500F0FFFF33FF66BB195A6683C33466391875120FB7503C03D0BBE944000083C367391A74072D00100000EBDA8BF8B8????
; src=skylly3/CoolDumpper

[Themida (Themida 1.2.0.1 (compressed) -> Oreans Technolog)]
signature = B80000????600BC07458E8000000005805430000008038E9750361EB35E800000000582500F0FFFF33FF66BB195A6683C33466391875120FB7503C03D0BBE944000083C367391A74072D00100000EBDA8BF8B8??????0003C7B9??????0003CFEB0AB8????????B95A??????5051E884000000E800000000582D26000000B9EF010000C600E983E90589480161E9AF0100000200000091000000000000000000000000
; src=nop-74/unpackers

[Themida (Themida 1.2.0.1 -> Oreans Technologies (h))]
signature = 8BC58BD460E8000000005D81ED????35098995????350989B5????35098985????350983BD????350900740C8BE88BE2B801000000C20C008B4424248985????35096A45E8A3000000689A748307E8DF00000068254B890AE8D5000000E9110200000000
ep_only = false
; src=nop-74/unpackers

[Themida (Themida 1.9.2.0)]
signature = 8BC58BD460E8000000005D81ED????????8995????????89B5????????8985????????83BD????????00740C8BE88BE2B801000000C20C008B4424248985????????6A45E8A3000000689A748307E8DF0000006825
ep_only = false
; src=nop-74/unpackers

[Themida (Themida Winlicense v2.1.1.0 STD by ASL)]
signature = 83EC045053E801000000CC588BD8402D00????002D2BE85F000520E85F00803BCC7519C60300BB0010000068????????68??
; src=neoz/peid-rs

[Themida (Themida v1.x - v2.x)]
signature = B800000000600BC07468E800000000
; src=salmanmallah/packerscope

[Themida (Themida v2.x (variant))]
signature = 8BC58BD460E8000000005D81ED??????00
; src=salmanmallah/packerscope

[Themida (Themida/WinLicense -> Oreans Technologies)]
signature = B800000000600BC07458E8000000005805??0000008038E975??61EB??E8
; src=skylly3/CoolDumpper

[Themida (Themida/WinLicense V2.0.1.0 + [Hide from PE scan)]
signature = 00000000????????000000006B65726E656C33322E646C6C00????????0000000000000000????????????????00000000000000000000000000000000000000000000000000000000000000000000000000000000
ep_only = false
; src=nop-74/unpackers

[Themida (Themida|WinLicense V1.8.x-V1.9.x -> Oreans * If )]
signature = B8????????600BC07468E8000000005805530000008038E9751361EB45DB2D????????FFFFFFFFFFFFFFFF3D????????0000582500F0FFFF33FF66BB????6683????66391875120FB7503C03D0BB????????83C3??391A74072D????????EBDA8BF8B8????????03C7B9????????03CFEB0AB8????????B9????????5051E8????????E8????????582D????????B9????????C600E983E90589480161E9????????????????????BC??????????????????60
; src=nop-74/unpackers

[Themida (Themida|WinLicense V1.9.1.0 -> Oreans Technologi)]
signature = B8????????600BC07468E8000000005805530000008038E9751361EB45DB2D????????FFFFFFFFFFFFFFFF3D????????0000582500F0FFFF33FF66BB????6683????66391875120FB7503C03D0BB????????83C3??391A74072D????????EBDA8BF8B8????????03C7B9????????03CFEB0AB8????????B9????????5051E8????????E8????????582D????????B9????????C600E983E90589480161E9????????22
; src=nop-74/unpackers

[Themida (Themida|WinLicense V1.9.2.0 -> Oreans Technologi)]
signature = B8????????600BC07468E8000000005805530000008038E9751361EB45DB2D????????FFFFFFFFFFFFFFFF3D????????0000582500F0FFFF33FF66BB????6683????66391875120FB7503C03D0BB????????83C3??391A74072D????????EBDA8BF8B8????????03C7B9????????03CFEB0AB8????????B9????????5051E8????????E8????????582D????????B9????????C600E983E90589480161E9????????28
; src=nop-74/unpackers

[Themida (Themida|WinLicense V1.9.3.0 -> Oreans Technologi)]
signature = B8????????600BC07468E8000000005805530000008038E9751361EB45DB2D????????FFFFFFFFFFFFFFFF3D????????0000582500F0FFFF33FF66BB????6683????66391875120FB7503C03D0BB????????83C3??391A74072D????????EBDA8BF8B8????????03C7B9????????03CFEB0AB8????????B9????????5051E8????????E8????????582D????????B9????????C600E983E90589480161E9????????????????????BC????????28
; src=nop-74/unpackers

[Themida (themida 1.0.0.5 -> http://www.oreans.co)]
signature = B800000000600BC07458E8000000005805430000008038E9750361EB35E800000000582500F0FFFF33FF66BB195A6683C33466391875120FB7503C03D0BBE9
; src=nop-74/unpackers

[Themida [Suspicious_Section_Names]]
signature = 2E 74 68 65 6D 69 64 61
ep_only = false
; src=bugourmet/pypeof

[Themida [Themida_packed]]
signature = 8B C5 8B D4 60 E8 00 00 00 00 5D 81 ED
ep_only = false
; src=salmanmallah/packerscope

[Themida [Themida_v2x]]
signature = 2E 77 69 6E 6C 69 63 65 6E 73 65
ep_only = false
; src=Hackerchen716/smart-unpacker

[UPX (Packer=UPX Compresor..Gratuito... www.upx.source)]
signature = 60BE??0004008DBE????0FFF
; src=nop-74/unpackers

[UPX (Simple UPX Cryptor v30.4.2005 [One layer encrypt)]
signature = 60B8??????00B9??010000803408??E2FA6168??????00
; src=nop-74/unpackers

[UPX (Simple UPX Cryptor v30.4.2005 [multi layer encry)]
signature = 60B8??????00B918000000803408??E2FA6168??????00
; src=nop-74/unpackers

[UPX (Simple UPX Cryptor v30.4.2005 [multi layer encry)]
signature = 60B8????????B918000000803408??E2FA6168
; src=nop-74/unpackers

[UPX (UPX + ECLiPSE laye)]
signature = B8????????B9????????33D2EB010F56EB010FE803000000EB010FEB010F5EEB
; src=nop-74/unpackers

[UPX (UPX - ARM Little En. cpu : 01c0 sign - A.S.L )]
signature = FF4F2DE920308FE20700B3E8100C93E80290A0E10D0000EB0400A0E3010000EBFF4FBDE820F09FE514F09FE500????00????
; src=neoz/peid-rs

[UPX (UPX -> www.upx.sourceforge.net)]
signature = 60BE??04?008DBE????F?FF
; src=packing-box/peid

[UPX (UPX 0.89.6 - 1.02 / 1.05 - 1.24 (Delphi) stub)]
signature = E8FC7E0000E916FEFFFFFF35B4F04100E8256E000085C0597402FFD06A19E8B36600006A016A00E81154000083C40CE916530000CCCCCCCCCCCCCCCC578B7C24
; src=nop-74/unpackers

[UPX (UPX 1.xx - 3.xx -> * Signed by Solenij)]
signature = 60BE00????008DBE00????FF5783
; src=nop-74/unpackers

[UPX (UPX 1.xx - 3.xx -> * Signed by Solenij)]
signature = 60BE00????008DBE00????FF57EB
; src=nop-74/unpackers

[UPX (UPX 1.xx - 3.xx -> * Signed by Solenij)]
signature = 60BE00????008DBE00????FFC787
; src=nop-74/unpackers

[UPX (UPX 1.xx - 3.xx -> * Signed by Solenij)]
signature = 60BE00????018DBE00????FF5783
; src=nop-74/unpackers

[UPX (UPX 1.xx - 3.xx -> * Signed by Solenij)]
signature = 60BE00????018DBE00????FF57EB
; src=nop-74/unpackers

[UPX (UPX 1.xx - 3.xx -> * Signed by Solenij)]
signature = 60BE00????018DBE00????FFC787
; src=nop-74/unpackers

[UPX (UPX Alternative stub)]
signature = 01DB078B1E83EEFC11DBEDB80100000001DB078B1E83EEFC11DB11C001DB73
; src=nop-74/unpackers

[UPX (UPX Modified stu)]
signature = 79070FB707475047B95748F2AE55FF9684??000009C07407890383C304EBD8FF9688??000061E9
; src=nop-74/unpackers

[UPX (UPX Modifier v0.1)]
signature = 50BE????????8DBE????????5783
; src=nop-74/unpackers

[UPX (UPX Protector v1.0)]
signature = EBEC????????8A064688074701DB75
; src=nop-74/unpackers

[UPX (UPX Scrambler)]
signature = E8000000005983C10751C3C3BE????????83EC04
; src=salmanmallah/packerscope

[UPX (UPX exe - ARM Little En. Cpu BIG sign - A.S.L )]
signature = FF4F2DE920308FE20700B3E8100C93E80290A0E10D0000EB0400A0E3010000EBFF4FBDE820F09FE514F09FE500??????????
; src=neoz/peid-rs

[UPX (UPX v0.5)]
signature = 60E8000000005883E83D508DB8??????FF578DB0D801????83CDFF31DB????????01DB75078B1E83EEFC11DB730B8A0646880747EBEB
; src=nop-74/unpackers

[UPX (UPX v0.6)]
signature = 60E8000000005883E83D508DB8??????FF57668187????????????8DB0F001????83CDFF31DB909090EB0890908A064688074701DB75
; src=nop-74/unpackers

[UPX (UPX v0.60 - v0.6)]
signature = 60E8000000005883E83D508DB8??????FF578DB0
; src=nop-74/unpackers

[UPX (UPX v0.7)]
signature = 60E8000000005883E83D508DB8??????FF57668187????????????8DB0EC01????83CDFF31DBEB07908A064688074701DB75
; src=nop-74/unpackers

[UPX (UPX v0.70)]
signature = FFFFFFFF????????60BE????BF????89F1061E07FDF3A4FCF7E19387F783
ep_only = false
; src=nop-74/unpackers

[UPX (UPX v0.71 - v0.7)]
signature = 60E80000000083CDFF31DB5E8DBEFA????FF57668187????????????81C6B301????EB0A????????8A064688074701DB75
; src=nop-74/unpackers

[UPX (UPX v0.76.1 [sys])]
signature = FFFFFFFF????????60BE????BF????89F1061E07FDF3A4FC
ep_only = false
; src=nop-74/unpackers

[UPX (UPX v0.80 - v0.8)]
signature = ????????????????????????????????????????????????8A064688074701DB75078B1E83EEFC11DB72EDB801??????01DB75078B1E83EEFC11DB11C001DB77EF75098B1E83EE
; src=nop-74/unpackers

[UPX (UPX v0.81 - v0.84 Modified)]
signature = 01DB??078B1E83EEFC11DB??EDB80100000001DB??078B1E83EEFC11DB11C001DB77
; src=nop-74/unpackers

[UPX (UPX v0.89.6 - v1.02 / v1.05 - v1.2)]
signature = ????????????????????????????????????????????????8A064688074701DB75078B1E83EEFC11DB72EDB801??????01DB75078B1E83EEFC11DB11C001DB73??75??8B1E83EE
; src=nop-74/unpackers

[UPX (UPX v0.89.6 - v1.02 / v1.05 - v1.22 -> Laszlo & )]
signature = ????????????????????????????????????????????????????8A064688074701DB75078B1E83EEFC11DB72EDB801??????01DB75078B1E83EEFC11DB11C001DB73??75??8B1E83EEFC
; src=nop-74/unpackers

[UPX (UPX v0.89.6 - v1.02 / v1.05 - v1.22 Modified)]
signature = 01DB??078B1E83EEFC11DB??EDB80100000001DB??078B1E83EEFC11DB11C001DB73
; src=nop-74/unpackers

[UPX (UPX v0.89.6 - v1.02 / v1.05 -v1.22 (Delphi) stu)]
signature = 60BE????????8DBE????????C787????????????????5783CDFFEB0E????????8A064688074701DB7507
; src=nop-74/unpackers

[UPX (UPX v1.03 - v1.0)]
signature = ????????????????????????????????????????????????8A064688074701DB75078B1E83EEFC11DB8A0772EBB80100000001DB75078B1E83EEFC11DB11C001DB73??75??8B1E83EE
; src=nop-74/unpackers

[UPX (UPX v1.03 - v1.04 Modified)]
signature = 01DB??078B1E83EEFC11DB8A07??EBB80100000001DB??078B1E83EEFC11DB11C001DB73
; src=nop-74/unpackers

[UPX (UPX v1.06 - v1.24)]
signature = 60BE????????8DBE????????5783CDFF
; src=salmanmallah/packerscope

[UPX (UPX v2.00 - v2.90)]
signature = 60BE????????8DBE????????5789E58D9C24
; src=salmanmallah/packerscope

[UPX (UPX v3.0x)]
signature = 60BE????????8DBE????????5789E58D9C2480C1FFFF
; src=salmanmallah/packerscope

[UPX (UPX v3.91 - v4.x)]
signature = 555383EC??8B??????????85C90F84
; src=salmanmallah/packerscope

[UPX (UPX v5.x - 6.x x64)]
signature = 53565755488D35????????488DBE????????5731DB31C948
; src=salmanmallah/packerscope

[UPX (UPX-LOCK)]
signature = 60E8000000005D81ED????????60E82B03000061
; src=skylly3/CoolDumpper

[UPX (UPX-Scrambler RC v1.)]
signature = 9061BE????????8DBE????????5783CD
; src=nop-74/unpackers

[UPX (UPX-Scrambler RC v1.x -> �0nT�oL)]
signature = 60E80000000083CDFF31DB5E8DBEFA????FF57668187??????00??0081C6B3010000EB0AEBDAEBD8
; src=nop-74/unpackers

[UPX (UPX-Shit v0.1 -> 500mh)]
signature = E8000000005E83C614AD89C7AD89C1AD300747E2FBADFFE0C300????00??????00??????01??????005550582D536869742076302E31202D207777772E626C61636B6C6F6769632E6E6574202D20636F6465206279205B3530306D687A
; src=nop-74/unpackers

[UPX (UPX-Shit v0.1 -> 500mh)]
signature = E8000000005E83C614AD89C7AD89C1AD300747E2FBADFFE0C300????00??????00??????????????005550582D536869742076302E31202D207777772E626C61636B6C6F6769632E6E6574202D20636F6465206279205B3530306D687A
; src=nop-74/unpackers

[UPX (UPX-Shit v0.1 -> 500mh)]
signature = E8????????5E83C6??AD89C7AD89C1AD300747E2??ADFFE0
; src=nop-74/unpackers

[UPX (UPX-Shit v0.1 -> 500mhz)]
signature = E8000000005E83C614AD89C7AD89C1AD300747E2FBADFFE0C300????00??????00??????<SPANSTYLE="FONT-WEIGHT:BOLD">01</SPAN>??????005550582D536869742076302E31202D207777772E626C61636B6C6F6769632E6E6574202D20636F6465206279205B3530306D687A5D
; src=neoz/peid-rs

[UPX (UPXFreak V0.1 -> HMX010)]
signature = BE????????83C601FFE600
; src=nop-74/unpackers

[UPX (UPXScramb v2.2 [18.05.2006] -> * Signed by Solen)]
signature = 60BE00????008DBE00????FF5783??????00????????90908A064688074701DB75078B1E83EEFC
; src=nop-74/unpackers

[UPX (UPXScramb v2.2 [18.05.2006] -> * Signed by Solen)]
signature = 60BE00????018DBE00????FF5783??????00????????90908A064688074701DB75078B1E83EEFC
; src=nop-74/unpackers

[UPX (UPXScramb v2.2 [18.05.2006] -> * Signed by Solen)]
signature = 60BE00????018DBE00????FFC787??????00????????5783CDFFEB0E909090908A064688074701
; src=nop-74/unpackers

[UPX (UPXShit 0.0)]
signature = B8????4300B915000000803408??E2FAE9D6FFFF
; src=nop-74/unpackers

[UPX (UPXcrypter -> archphase/NW)]
signature = BF??????0081FF??????007410812F??00000083C704BB05????00FFE3BE??????00FFE6000000
; src=nop-74/unpackers

[UPX (Upx)]
signature = 60BE00C043008DBE0050FCFF5789E58D9C2480C1FFFF31C05039DC75FB464653681DA604005783C3045368450F01005683C3045350C703030000009090909090
; src=nop-74/unpackers

[UPX [CommonPackerArtifacts]]
signature = 54 68 69 73 20 66 69 6C 65 20 69 73 20 70 61 63 6B 65 64
ep_only = false
; src=DamonZS/PE-reverse-skill

[UPX [SUSP_ELF_LNX_UPX_Compressed_File]]
signature = 24 49 64 3A 20 55 50 58
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[UPX [SUSP_ELF_LNX_UPX_Compressed_File]]
signature = 24 49 6E 66 6F 3A 20 54 68 69 73 20 66 69 6C 65 20 69 73 20 70 61 63 6B 65 64 20 77 69 74 68 20 74 68 65 20 55 50 58 20 65 78 65 63 75 74 61 62 6C 65 20 70 61 63 6B 65 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[UPX [SUSP_ELF_LNX_UPX_Compressed_File]]
signature = 50 52 4F 54 5F 45 58 45 43 7C 50 52 4F 54 5F 57 52 49 54 45 20 66 61 69 6C 65 64 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[UPX [SUSP_HxD_Icon_Anomaly_May23_1]]
signature = 00 4D 00 61 00 EB 00 6C 00 20 00 48 00 F6 00 72 00 7A
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[UPX [SUSP_HxD_Icon_Anomaly_May23_1]]
signature = 99 00 77 0D DD 09 99 80 99 00 77 0D DD 09 99 80 99 00 77 0D DD 09 99 80 99 00 77 0D DD 09 99 80 99 00 77 0D DD 09 99 80 99 00 77 0D DD 09 99 80 99 00 77 0D DD 09 99 80 99 00 77 0D DD 09 99 80 99 00 77 0D DD 09 99 80 99 00 77 0D D0 99 98 09 99 99 00 0D D0 99 98 09 99 99 00 0D D0 99 98 09 99 99 00 0D D0 99 98 0F F9 99 00 0D D0 99 98 09 9F 99 00 0D D0 99 98 09 FF 99 00 0D D0 99 98 09 FF 99 00 0D D0 99 98 09 99 99 00 0D D0 99 98 0F F9 99 00 0D D0 99 98 09 99 99 00 0D 09 99 80 9F F9 99 99 00 09 99 80 99 F9 99 99 00 09 99 80 FF
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[UPX [SUSP_HxD_Icon_Anomaly_May23_1]]
signature = FF FF FF FF FF FF FF FF FF FF FF FF FF FF B9 DE FA 68 B8 F4 39 A2 F1 39 A2 F1 39 A2 F1 39 A2 F1 39 A2 F1 39 A2 F1 68 B8 F4 B9 DE FA FF FF FF FF FF FF FF FF FF FF FF FF FF FF FF FF FF FF FF FF
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[UPX [Suspicious_UPX_Packed]]
signature = 55 50 58 21 0D 09 02 07
ep_only = false
; src=bugourmet/pypeof

[UPX [UPX_Packed]]
signature = 24 49 6E 66 6F 3A 20 54 68 69 73 20 66 69 6C 65 20 69 73 20 70 61 63 6B 65 64 20 77 69 74 68 20 74 68 65 20 55 50 58
ep_only = false
; src=ghostisanonymous007-sketch/arqre

[UPX [UPX_compressed]]
signature = 60 89 E5 31 D2 64 8B 52 30
ep_only = false
; src=Hackerchen716/smart-unpacker

[UPX [UPX_packed]]
signature = 53 56 57 55 48 8D 35 ?? ?? ?? ?? 48 8D BE ?? ?? ?? ?? 57 31 DB
ep_only = false
; src=salmanmallah/packerscope

[UPX [UPX_v3x]]
signature = 60 BE ?? ?? ?? ?? 8D BE ?? ?? ?? ?? 57 EB 10
ep_only = false
; src=Hackerchen716/smart-unpacker

[UPX [mirai_sora_packed_arm]]
signature = 24 49 64 3A 20 55 50 58 20 33 2E 39 34 20 43 6F 70 79 72 69 67 68 74 20 28 43 29 20 31 39 39 36 2D 32 30 31 37 20 74 68 65 20 55 50 58 20 54 65 61 6D 2E 20 41 6C 6C 20 52 69 67 68 74 73 20 52 65 73 65 72 76 65 64 2E 20 24
ep_only = false
; format = elf
; src=gemesa/threat-detection-rules

[UPX [mirai_sora_packed_arm]]
signature = 24 49 6E 66 6F 3A 20 54 68 69 73 20 66 69 6C 65 20 69 73 20 70 61 63 6B 65 64 20 77 69 74 68 20 74 68 65 20 55 50 58 20 65 78 65 63 75 74 61 62 6C 65 20 70 61 63 6B 65 72 20 68 74 74 70 3A 2F 2F 75 70 78 2E 73 66 2E 6E 65 74 20 24
ep_only = false
; format = elf
; src=gemesa/threat-detection-rules

[UPX [mirai_sora_packed_arm]]
signature = 61 79 6D 26 2C 5A 59 65 43
ep_only = false
; format = elf
; src=gemesa/threat-detection-rules

[UPX [upx_entry_point]]
signature = 00 18 d0 4d e2 9c 00 00 eb 00 10 81 e0 3e 40 2d e9 00 50 e0 e3 02 41 a0 e3 19 00 00 ea 1a 00 bd
ep_only = false
; format = elf
; src=123456789zws/upx-recovery-tool

[UPX [upx_entry_point]]
signature = 04 11 ?? ?? 27 f7 00 00 90 99 00 00 24 01 fa 00 90 98 00 01 33 22 00 07 00 19 c8 c2 03 21 08 04
ep_only = false
; format = elf
; src=123456789zws/upx-recovery-tool

[UPX [upx_entry_point]]
signature = 04 11 ?? ?? 27 fe 00 00 27 bd ff fc af bf 00 00 00 a4 28 20 ac e6 00 00 3c 0d 80 00 01 a0 48 21 24 0b 00 01 04 11
ep_only = false
; format = elf
; src=123456789zws/upx-recovery-tool

[UPX [upx_entry_point]]
signature = 18 d0 4d e2 ?? 02 00 eb 00 c0 dd e5 0e 00 5c e3 ?? 02 00 1a 0c 48 2d e9 00 b0 d0 e5 06 cc a0 e3
ep_only = false
; format = elf
; src=123456789zws/upx-recovery-tool

[UPX [upx_entry_point]]
signature = 1c c0 4f e2 06 4c 9c e8 02 00 a0 e1 0c b0 8b e0 0c a0 8a e0 00 30 9b e5 01 90 4c e0 01 20 a0 e1
ep_only = false
; format = elf
; src=123456789zws/upx-recovery-tool

[UPX [upx_entry_point]]
signature = 48 00 ?? ?? 28 07 00 0e 40 82 0a 4c 94 21 ff e8 7c 08 02 a6 7c c9 33 78 81 06 00 00 7c a7 2b 78
ep_only = false
; format = elf
; src=123456789zws/upx-recovery-tool

[UPX [upx_entry_point]]
signature = 48 00 ?? ?? 7c 00 29 ec 7d a8 02 a6 28 07 00 02 40 82 00 e4 90 a6 00 00
ep_only = false
; format = elf
; src=123456789zws/upx-recovery-tool

[UPX [upx_entry_point]]
signature = 50 52 e8 ?? ?? ?? ?? 55 53 51 52 48 01 fe 56 41 80 f8 0e 0f ?? ?? ?? ?? ?? 55 48 89 e5 44 8b 09
ep_only = false
; format = elf
; src=123456789zws/upx-recovery-tool

[UPX [upx_entry_point]]
signature = 50 52 e8 ?? ?? ?? ?? 55 53 51 52 48 01 fe 56 48 89 fe 48 89 d7 31 db 31 c9 48 83 cd ff e8
ep_only = false
; format = elf
; src=123456789zws/upx-recovery-tool

[UPX [upx_entry_point]]
signature = 50 E8 ?? ?? ?? ?? EB 0E 5A 58 59 97 60 8A 54 24 20 E9 ?? ?? ?? ?? 60
ep_only = false
; format = elf
; src=123456789zws/upx-recovery-tool

[UPX [upx_entry_point]]
signature = ?? ?? 11 04 00 00 fe 27 fc ff bd 27 00 00 bf af 20 28 a4 00 00 00 e6 ac 00 80 0d 3c 21 48 a0 01 01 00 0b 24 ?? ?? 11 04
ep_only = false
; format = elf
; src=123456789zws/upx-recovery-tool

[UPX [upx_init_code_not_ep]]
signature = ?? ?? 11 04 00 00 f7 27 00 00 99 90 00 fa 01 24 01 00 98 90 07 00 22 33 c2 c8 19 00 04 08 21 03
ep_only = false
; format = elf
; src=123456789zws/upx-recovery-tool

[UPX [webshell_zacosmall]]
signature = 3C 46 4F 52 4D 20 4D 45 54 48 4F 44 3D 47 45 54 20 41 43 54 49 4F 4E 3D 27 63 6D 64 6A 73 70 2E 6A 73 70 27 3E
ep_only = false
; src=PinDemonium/PinDemonium

[UPX [webshell_zacosmall]]
signature = 3C 6F 70 74 69 6F 6E 20 76 61 6C 75 65 3D 22 63 61 74 20 2F 65 74 63 2F 70 61 73 73 77 64 22 3E 2F 65 74 63 2F 70 61 73 73 77 64 3C 2F 6F 70 74 69 6F 6E 3E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[UPX [webshell_zacosmall]]
signature = 69 66 28 24 63 6D 64 21 3D 3D 27 27 29 7B 20 65 63 68 6F 28 27 3C 73 74 72 6F 6E 67 3E 27 2E 68 74 6D 6C 73 70 65 63 69 61 6C 63 68 61 72 73 28 24 63 6D 64 29 2E 22 3C 2F 73 74 72 6F 6E 67 3E 3C 68 72 3E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[UPX [webshell_zacosmall]]
signature = 70 75 62 6C 69 63 20 4A 79 74 68 6F 6E 53 68 65 6C 6C 28 69 6E 74 20 63 6F 6C 75 6D 6E 73 2C 20 69 6E 74 20 72 6F 77 73 2C 20 69 6E 74 20 73 63 72 6F 6C 6C 62 61 63 6B 29 20 7B
ep_only = false
; src=PinDemonium/PinDemonium

[UPX [webshell_zacosmall]]
signature = 74 68 69 73 28 6E 75 6C 6C 2C 20 50 79 2E 67 65 74 53 79 73 74 65 6D 53 74 61 74 65 28 29 2C 20 63 6F 6C 75 6D 6E 73 2C 20 72 6F 77 73 2C 20 73 63 72 6F 6C 6C 62 61 63 6B 29 3B
ep_only = false
; src=PinDemonium/PinDemonium

[UPX [webshell_zacosmall]]
signature = 76 61 72 20 66 6C 61 67 20 3D 20 22 3F 74 78 74 3D 22 20 2B 20 28 64 6F 63 75 6D 65 6E 74 2E 67 65 74 45 6C 65 6D 65 6E 74 42 79 49 64 28 22 64 6C 22 29 2E 63 68 65 63 6B 65 64 20 3F 20 22 32 22 3A 22 31 22 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[UPolyX (UPolyX v0.)]
signature = 558BEC??00BD46008B??B9??00000080????51????????00????????????????????????????????????????????????????0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
ep_only = false
; src=nop-74/unpackers

[UPolyX (UPolyX v0.)]
signature = 83EC0489??2459????0000
ep_only = false
; src=nop-74/unpackers

[UPolyX (UPolyX v0.)]
signature = ??00BD4600????????????????????????????????????????????????????????????????????????????????????0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
ep_only = false
; src=nop-74/unpackers

[UPolyX (UPolyX v0.)]
signature = BB00BD460083EC04891C24??B9??0000008033????????????00??????????????????????????00????????????????????????000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
ep_only = false
; src=nop-74/unpackers

[UPolyX (UPolyX v0.)]
signature = E8000000005983C10751C3C3??00BD460083EC0489??24B9??00000081????????00??????????????????????????????????????????000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
ep_only = false
; src=nop-74/unpackers

[UPolyX (UPolyX v0.)]
signature = E8000000005983C10751C3C3??00BD4600??B9??000000??????????????????????????????????????????????????????0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
ep_only = false
; src=nop-74/unpackers

[UPolyX (UPolyX v0.)]
signature = EB01C3??00BD4600????????????????????????????????????????????????????????????????????????????????????????????00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
ep_only = false
; src=nop-74/unpackers

[UPolyX (UpolyX v0.5)]
signature = 0FA5F70FADFD31CB0FABC115EDFCCF56C1E18CF7C08D1C6F760FBAE9AC0FC1F18AE2F7D30FBCC813F58D2DC37A55C40FBCFEB4630FACEAB13C8F0FB3CE65F7C5
; src=nop-74/unpackers

[UPolyX (UpolyX v0.5)]
signature = 36C1E114D1D684F18BD989F9150D9CEFF6EB012CFFC60FCD87DAEB01240FB7FD69EF43FAD54413F5F6DC33D923CF0FBAFFFD0FBCFE0FAFEF35D9381B720FA3FD
; src=nop-74/unpackers

[UPolyX (UpolyX v0.5)]
signature = 410FAFFE0FBAE51BF6DA0FC9EB01F50FCF0FBAE503F6DAF287F14D87DA0FC1C8C7C6756497FEF7D169FE1584371E21F9FFC64D31CBC1E10C13F50FBEEA33D9B9
; src=nop-74/unpackers

[Unknown Crypter (Fly-Crypter 1.0 -> ut1lz)]
signature = 53565755BB2C????44BE00304444BF20????44807B28007516833F0074118B1789D033D289178BE8FFD5833F0075EF833D04304444007406FF1558304444807B2802750A833E00750533C089430CFF152030444480
ep_only = false
; src=nop-74/unpackers

[Unknown Crypter (deep-CRyPTer v0.1c)]
signature = ??E90000E8????598BE981??????81??????BE????8D??????66????66????8D??????8BD78BDF
; src=nop-74/unpackers

[Unknown Crypter (deep-CRyPTer v0.1c)]
signature = ??E9????E8????598BE981??????81??????BE????8D??????66????66????8D??????8BD78BDF
; src=nop-74/unpackers

[Unknown Crypter (deep-CRyPTer v0.1c)]
signature = ??E9J1J1E8????598BE981??????81??????BE????8D??????66????66????8D??????8BD78BDF
; src=wolfram77web/app-peid

[Unknown Crypter (y0da's Crypter v1.)]
signature = 60E8000000005D81ED8A1C4000B99E0000008DBD4C2340008BF7
; src=nop-74/unpackers

[Unknown Crypter (y0da's Crypter v1.)]
signature = 60E8000000005D81EDE71A4000E8A1000000E8D1000000E885010000F7
; src=nop-74/unpackers

[Unknown Crypter [HKTL_NET_GUID_Crypter_Runtime_AV_s_bypass]]
signature = 63 32 35 65 33 39 61 39 2D 38 32 31 35 2D 34 33 61 61 2D 39 36 61 33 2D 64 61 30 65 39 35 31 32 65 63 31 38
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Crypter [HKTL_NET_GUID_Lime_Crypter]]
signature = 66 39 33 63 39 39 65 64 2D 32 38 63 39 2D 34 38 63 35 2D 62 62 39 30 2D 64 64 39 38 66 31 38 32 38 35 61 36
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Crypter [MAL_Cronos_Crypter_Salt]]
signature = 1A 14 CA EA 88 7B 45 2F
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[Unknown Crypter [MAL_Cronos_Crypter_Strings]]
signature = 43 72 6F 6E 6F 73 2D 43 72 79 70 74 65 72
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[Unknown Crypter [MAL_GoziCrypter_Dec20_1]]
signature = 89 05 ?? ?? ?? ?? 81 2d ?? ?? ?? ?? 01 00 00 00 81 3D ?? ?? ?? ?? 00 00 00 00
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Crypter [MAL_Noogen_Stealer_Stage0_1_Crypter]]
signature = 20 01 d6 0c 00 7b 4f dc f4 b2 f6 97 de
ep_only = false
; src=salmanmallah/noogen-stealer-malware-analysis

[Unknown Crypter [MAL_Noogen_Stealer_Stage0_1_Crypter]]
signature = 4E 6F 6F 67 65 6E 2E 56 61 6C 69 64 61 74 69 6F 6E
ep_only = false
; src=salmanmallah/noogen-stealer-malware-analysis

[Unknown Crypter [MAL_Noogen_Stealer_Stage0_1_Crypter]]
signature = 66 78 61 77 2E 72 65 73 6F 75 72 63 65 73
ep_only = false
; src=salmanmallah/noogen-stealer-malware-analysis

[Unknown Crypter [MAL_RANSOM_ContiCrypter]]
signature = 4C 8D 05 ?? ?? ?? ?? 48 C7 44 24 28 00 00 00 00 C7 44 24 20 00 00 00 00 e8
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Crypter [MAL_RANSOM_ContiCrypter]]
signature = 53 48 83 EC 20 89 CB 48 8D 0D ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 01 D8 48 83 C4 20 5B C3
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Crypter [MAL_RANSOM_ContiCrypter]]
signature = C7 ?? 24 ?? 00 00 00 00 89 44 24 ?? C7 ?? 24 ?? ?? ?? ?? ?? C7 ?? 24 ?? 00 00 00 00
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Crypter [SI_CRYPT_ScrubCrypt_BAT_Jan24]]
signature = 40 65 63 68 6F 20 6F 66 66
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[Unknown Crypter [SI_CRYPT_hXOR_Jan24]]
signature = 43 3A 5C 55 73 65 72 73 5C 73 6F 6E 79 5C 44 65 73 6B 74 6F 70 5C 50 61 63 6B 65 72 5C
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[Unknown Crypter [SI_CRYPT_hXOR_Jan24]]
signature = 48 3A 5C 4C 69 62 72 61 72 69 65 73 5C 4D 79 20 44 6F 63 75 6D 65 6E 74 73 5C 44 72 6F 70 62 6F 78 5C 4E 67 65 65 20 41 6E 6E 20 50 6F 6C 79 5C 53 65 6D 65 73 74 65 72 20 35 5C 50 61 63 6B 65 72
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[Unknown Crypter [SI_CRYPT_hXOR_Jan24]]
signature = 68 58 4F 52 20 55 6E 2D 50 61 63 6B 65 72 20 62 79 20 41 66 69 66 2C 20 32 30 31 32
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[Unknown Crypter [TrueCrypt_crypter]]
signature = 55 48 89 E5 48 83 EC 10 ?? ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 85 FF 75 18
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[Unknown Crypter [TrueCrypt_crypter]]
signature = 61 2E 6F 75 74 2E 65 78 65 00 5F 63 67
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[Unknown Crypter [TrueCrypt_crypter]]
signature = 77 69 6E 65 5F 67 65 74
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[Unknown Obfuscator [APT_CN_TwistedPanda_SPINNER_1]]
signature = 8D 83 ?? ?? ?? ?? 80 B3 ?? ?? ?? ?? ?? 89 F1 6A 01 50 E8 ?? ?? ?? ?? 80 B3
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [APT_CN_TwistedPanda_SPINNER_1]]
signature = C7 ?? ?? ?? 00 00 00 C7 ?? ?? ?? 00 00 00 C6
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [BankingTrojan_Obfuscated_Loader]]
signature = 42 61 73 65 36 34 2E 64 65 63 6F 64 65
ep_only = false
; src=goralm128/apk-inspector

[Unknown Obfuscator [BankingTrojan_Obfuscated_Loader]]
signature = 43 6C 61 73 73 2E 66 6F 72 4E 61 6D 65
ep_only = false
; src=goralm128/apk-inspector

[Unknown Obfuscator [BatCloak_Obfuscated_Batch]]
signature = 2D 2D 2D 2D 2D 42 45 47 49 4E 20
ep_only = false
; src=maya-thorne/cmd-ast-deobfuscator

[Unknown Obfuscator [BatCloak_Obfuscated_Batch]]
signature = 43 52 4C 2D 2D 2D 2D 2D
ep_only = false
; src=maya-thorne/cmd-ast-deobfuscator

[Unknown Obfuscator [ChatGPT_Trial_Stealer_Windows_JSLoader]]
signature = 34 35 2E 31 33 37 2E 39 39 2E 31 32 31
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[Unknown Obfuscator [ChatGPT_Trial_Stealer_Windows_JSLoader]]
signature = 44 65 6E 6F 2E 72 75 6E
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[Unknown Obfuscator [ChatGPT_Trial_Stealer_Windows_JSLoader]]
signature = 6D 73 2D 74 65 6C 65 6D 65 74 72 79 2D 67 61 74 65 77 61 79 2D 75 73 2E 63 6F 6D
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[Unknown Obfuscator [EXPL_Log4j_CVE_2021_44228_Dec21_Soft]]
signature = 24 7B 6A 6E 64 69 3A 6C 64 61 70 3A 2F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [EXPL_Log4j_CVE_2021_44228_Dec21_Soft]]
signature = 24 7B 6A 6E 64 69 3A 6C 64 61 70 73 3A 2F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [EXPL_Log4j_CVE_2021_44228_Dec21_Soft]]
signature = 24 7B 6A 6E 64 69 3A 72 6D 69 3A 2F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [EXPL_MAL_MalDoc_OBFUSCT_MHTML_Sep21_1]]
signature = 31 30 39 3B 26 23 31 30 34 3B 26 23 31 31 36 3B 26 23 31 30 39 3B 26 23 31 30 38 3B 26 23 35 38 3B 26 23 31 30 34 3B 26 23 31 31 36 3B 26 23 31 30 39 3B 26 23 31 30 38
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [EXT_SUSP_OBFUSC_macOS_RootHelper_Obfuscated]]
signature = 45 3A 20 6E 65 69 74 68 65 72 20 61 72 67 76 5B 30 5D 20 6E 6F 72 20 24 5F 20 77 6F 72 6B 73 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [EXT_SUSP_OBFUSC_macOS_RootHelper_Obfuscated]]
signature = 61 72 67 76 5B 25 64 5D 3D 25 2E 36 30 73 0A
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [EXT_SUSP_OBFUSC_macOS_RootHelper_Obfuscated]]
signature = 73 68 6C 6C 3D 25 73 0A
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [HKTL_CobaltStrike_SleepMask_Jul22]]
signature = 48 8B C4 48 89 58 08 48 89 68 10 48 89 70 18 48 89 78 20 45 33 DB 45 33 D2 33 FF 33 F6 48 8B E9 BB 03 00 00 00 85 D2 0F 84 81 00 00 00 0F B6 45
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [HKTL_NET_GUID_Obfuscator]]
signature = 38 66 65 35 62 38 31 31 2D 61 32 63 62 2D 34 31 37 66 2D 61 66 39 33 2D 36 61 33 63 66 36 36 35 30 61 66 31
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [MAL_CMD_Script_Obfuscated_Feb19_1]]
signature = 2C 31 25 0D 0A 65 63 68 6F 20 25 25
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [MAL_CMD_Script_Obfuscated_Feb19_1]]
signature = 40 65 63 68 6F 20 6F 66 66 0D 0A 73 65 74 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [MAL_CRIME_Unknown_LNK_Jun21_1]]
signature = 53 2D 31 2D 35 2D 32 31 2D 31 34 33 37 31 33 33 38 38 30 2D 31 30 30 36 36 39 38 30 33 37 2D 33 38 35 38 35 35 34 34 32 2D 31 30 30 34
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [MAL_RANSOM_DarkBit_Feb23_2]]
signature = 20 20 20 20 22 70 72 6F 63 65 73 73 65 73 22 3A 20 5B 5D 2C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [MAL_RANSOM_DarkBit_Feb23_2]]
signature = 5E 21 2A 20 25 21 28 21
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [MAL_RANSOM_DarkBit_Feb23_2]]
signature = 72 65 66 6C 65 63 74 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [Malware_JS_powershell_obfuscated]]
signature = 70 6F 22 20 2B 20 22 77 65 72 22 20 2B 20 22 73 68 22 20 2B 20 22 65 22 20 2B 20 22 6C 6C 22 3B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [Obfuscated_JS_April17]]
signature = 22 3B 66 75 6E 63 74 69 6F 6E 20 4D 61 69 6E 28 29 7B 66 6F 72 28 76 61 72 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [Obfuscated_JS_April17]]
signature = 29 29 3B 28 6E 65 77 20 46 75 6E 63 74 69 6F 6E 28
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [Obfuscated_JS_April17]]
signature = 3D 53 74 72 69 6E 67 2E 66 72 6F 6D 43 68 61 72 43 6F 64 65 28 70 61 72 73 65 49 6E 74 28
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [Obfuscated_VBS_April17]]
signature = 3A 3A 3A 3A 3A 3A 45 78 65 63 75 74 65 47 6C 6F 62 61 6C 20 75 6E 65 73 63 61 70 65 28 75 6E 65 73 63 61 70 65 28
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [PowerShell_Case_Anomaly]]
signature = 2D 6E 6F 70 72 6F 66 69 6C 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [PowerShell_Case_Anomaly]]
signature = 77 65 72 53 68 65 6C 6C 20 2D 65 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [PowerShell_Case_Anomaly]]
signature = 77 65 72 73 68 65 6C 6C 20 2D 65 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [PowerShell_ISESteroids_Obfuscation]]
signature = 24 7B 5F 5F 2F 5C 2F 3D 3D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [PowerShell_ISESteroids_Obfuscation]]
signature = 2F 5C 2F 3D 3D 3D 5C 5F 5F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [PowerShell_ISESteroids_Obfuscation]]
signature = 43 61 74 63 68 20 7B 20 7D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [REDLEAVES_DroppedFile_ObfuscatedShellcodeAndRAT_handkerchief]]
signature = 73 64 65 5e 60 74 75 74 6c 6f 60 6d 5e 6d 64 60 77 64 72 5e 65 6d 6d 6c 60 68 6f 2f 65 6d 6d
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [SUSP_GObfuscate_May21]]
signature = 0F B6 ?? ?? ?? 31 DA 88 ?? ?? ?? 40 83 ?? ?? 7D 09 0F B6
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [SUSP_GObfuscate_May21]]
signature = 0f b6 ?? ?? ?? 0f b6 ?? ?? ?? 31 d1 88 ?? ?? ?? 48 ff c0 48 83 f8 ?? 7c e7 48 c7
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [SUSP_GObfuscate_May21]]
signature = 0f b6 ?? ?? ?? 0f b6 ?? ?? ?? 31 d6 40 88 ?? ?? ?? 48 ff c1 48 83 f9 ?? 7c e6 48
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [VBS_Obfuscated_Mal_Feb18_1]]
signature = 2E 61 64 64 63 6F 64 65 28 41 28 20 41 72 72 61 79 28
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [VBS_Obfuscated_Mal_Feb18_1]]
signature = 41 28 20 41 72 72 61 79 28 20 28 31 2A 20 32 5E 31 20 29 2B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [VBS_Obfuscated_Mal_Feb18_1]]
signature = 66 61 6C 73 65 3A 41 41 2E 73 65 6E 64 3A 45 78 65 63 75 74 65 28 41 41 2E 72 65 73 70 6F 6E 73 65 74 65 78 74 29 3A 65 6E 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [WScriptShell_Case_Anomaly]]
signature = 57 53 43 52 49 50 54 2E 53 48 45 4C 4C 22 29 2E 52 55 4E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [WScriptShell_Case_Anomaly]]
signature = 57 53 63 72 69 70 74 2E 53 68 65 6C 6C 22 29 2E 52 75 6E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [WScriptShell_Case_Anomaly]]
signature = 77 73 63 72 69 70 74 2E 73 68 65 6C 6C 22 29 2E 72 75 6E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [gen_unicorn_obfuscated_powershell]]
signature = 2D 77 20 31 20 2D 43 20 22 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [gen_unicorn_obfuscated_powershell]]
signature = 2E 76 61 6C 75 65 2E 74 6F 53 74 72 69 6E 67 28 29 20 27 4A 41 42
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [gen_unicorn_obfuscated_powershell]]
signature = 2E 76 61 6C 75 65 2E 74 6F 53 74 72 69 6E 67 28 29 20 28 27 4A 41 42
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [susp_obf_py_marshal_module]]
signature = 65 78 65 63 28 6D 61 72 73 68 61 6C 2E 6C 6F 61 64 73 28 7A 6C 69 62 2E 64 65 63 6F 6D 70 72 65 73 73 28 62 27 78 5C 78 39 63
ep_only = false
; src=Unprotect-Project/Unprotect_Submission

[Unknown Obfuscator [webshell_php_by_string_obfuscation]]
signature = 27 65 76 27 2E 27 61 6C 27
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [webshell_php_by_string_obfuscation]]
signature = 2F 2A 2D 2F 2A 2D 2A 2F 22
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Obfuscator [webshell_php_by_string_obfuscation]]
signature = 7B 22 5F 50 22 2E 2F 2A 2D 2F 2A 2D 2A 2F 22 4F 53 22 2E 2F 2A 2D 2F 2A 2D 2A 2F 22 54 22 7D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer (CRC2COM v1.24 (packed))]
signature = EB008BFC83EF??83EC??BE????B9????57F3A45FFFE7
; src=nop-74/unpackers

[Unknown Packer (CRC2COM v1.24 (packed))]
signature = EBJ38BFC83EF??83EC??BE????B9????57F3A45FFFE7
; src=wolfram77web/app-peid

[Unknown Packer (EXE Packer v7.0 by TurboPower Software)]
signature = EBJ31E068CC383????0E1F01??????01??????BE????B9????FCAD3BC174
; src=wolfram77web/app-peid

[Unknown Packer (Fish Pe Packer V1.02 -> hellfish * Sign.By.fly *)]
signature = 60E8070000006168????????C35E568B5602??????AD01D05B36894302663EC743FAEB0553AD01D089C3C743FC00100000C743F8008000008953F4AD01D08943F0AD01D0894310526A04FF73FCAD506A003EFF5308
; src=nop-74/unpackers

[Unknown Packer (Fish Pe Packer V1.04-V1.0X -> hellfish * Sign.By)]
signature = 60B8????????FFD05A0000????????0000000000????????????????000000005756535589E58B452001452450FC8B751801751C568B7514AD92528A4EFE83C8FFD3E0F7D05088F183C8FFD3E0F7D05000D189F783
; src=nop-74/unpackers

[Unknown Packer (IMP-Packer 1.0 -> Mahdi Hezavehi [IMPOSTER] (h))]
signature = 28??????000000000000000040??????34??????00000000000000000000000000000000000000004C??????5C??????00000000????????????????000000004B45524E454C33322E646C6C000047657450726F634164647265737300004C6F61644C696272617279
ep_only = false
; src=nop-74/unpackers

[Unknown Packer (NX PE Packer v1.)]
signature = FF60FFCAFF00BADC0DE0400050006000700080
; src=nop-74/unpackers

[Unknown Packer (Name of the Packer v1.0)]
signature = 50E8????????5825??F0FFFF
; src=neoz/peid-rs

[Unknown Packer (Packer Name v1.0)]
signature = 60E8000000005D83ED06
ep_only = false
; src=salmanmallah/packerscope

[Unknown Packer (Packer=MASM/TASM Lenguaje Compilado)]
signature = 6A00E8????0000A3??324000E8????00
; src=nop-74/unpackers

[Unknown Packer (Packer=MASM/TASM Lenguaje Compilador)]
signature = 6A00E8??000000A3??324000E8??000000
; src=nop-74/unpackers

[Unknown Packer (Packer=MASM/TASM Lenguaje Compilador)]
signature = 6A00E8??000000A3????4000??????0000????000000????00????00????0000??????00??00??000000
; src=nop-74/unpackers

[Unknown Packer (Packer=MASM/TASMLenguajeCompilador)]
signature = 6A00E8??0?0000A3????4000??????0?0????000000????0????0????0?0??????0??0??0?000????????
; src=packing-box/peid

[Unknown Packer (hmimys's packer 1.0)]
signature = E8BA0000000300000000
; src=skylly3/CoolDumpper

[Unknown Packer [BitPaymer]]
signature = 61 55 FF 54 B7 01 B0 FF C9 C3 CC 89 45 FC
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [BitPaymer]]
signature = B9 ?? 00 00 00 FF 14 0F B8 FF 00 00 00 C3 89 45 FC
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [CN_Packed_Scanner]]
signature = 43 52 54 44 4C 4C 2E 44 4C 4C
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [CN_Packed_Scanner]]
signature = 5F 5F 47 65 74 4D 61 69 6E 41 72 67 73
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [Chafer_Packed_Mimikatz]]
signature = 43 6F 70 79 72 69 67 68 74 20 28 63 29 20 32 30 31 34 20 2D 20 32 30 31 35 20 4D 69 6E 69 73 6F 66 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [Chafer_Packed_Mimikatz]]
signature = 57 69 6E 64 6F 77 73 20 53 65 63 75 72 69 74 79 20 43 72 65 64 65 6E 74 69 61 6C 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [DeepPanda_sl_txt_packed]]
signature = 43 50 70 6F 72 74 73 2E 74 78 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [DeepPanda_sl_txt_packed]]
signature = 43 6F 6D 6D 61 6E 64 20 6C 69 6E 65 20 70 6F 72 74 20 73 63 61 6E 6E 65 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [LokiBot_Dropper_Packed_R11_Feb18]]
signature = 43 3A 5C 50 72 6F 67 72 61 6D 20 46 69 6C 65 73 20 28 78 38 36 29 5C 4D 69 63 72 6F 73 6F 66 74 20 56 69 73 75 61 6C 20 53 74 75 64 69 6F 5C 56 42 39 38 5C 56 42 36 2E 4F 4C 42
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [MAL_UNC2891_Steelcorgi]]
signature = 70 61 64 00 6C 63 6B 00
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [MAL_UNC2891_Steelcorgi]]
signature = FF 72 FF 6F FF 63 FF 2F FF 73 FF 65 FF 6C FF 66 FF 2F FF 65 FF 78 FF 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [MAL_WshRAT_Dotnet_Packer_Feb21]]
signature = 13 30 03 00 07 00 00 00 01
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [MAL_WshRAT_Dotnet_Packer_Feb21]]
signature = 1D D7 24 22 47 A6 B1 A5
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [MAL_WshRAT_Dotnet_Packer_Feb21]]
signature = BE DD 60 8C 34 49 9A 54 D2 40
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [MAL_mal_1_2a045bbc_deeplift]]
signature = 00 01 02 03 04 05 08 09 08 09 0A 0B 0C 0D 0E 0F 02 03 04 05 08 09 06 07 08 09 0A 0B 0C 0D 0E 0F 00 01 04 05 08 09 06 07 08 09 0A 0B 0C 0D 0E 0F 04 05 08 09 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [MAL_mal_1_2a045bbc_deeplift]]
signature = 36 64 37 37 63 36 65 37 65 39 32 38 33 32 63 32 35 30 34 33 32 62 63 64 39 33 39 66 32 37 66 32 37 30 34 37 30 39 61 31 65 64 37 66 37 32 38 34 66 31 38 62 64 32 32 36 35 65 35 32 31 65 63 35
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [MAL_mal_1_2a045bbc_deeplift]]
signature = 37 30 38 61 32 63 31 39 32 34 37 65 30 34 34 39 35 38 30 64 38 65 63 34 63 39 63 30 62 36 34 61 62 39 37 62 34 34 62 61 63 35 62 33 30 37 63 65 32 33 32 63 61 63 66 63 63 64 35 30 31 61 34 66 31 32 61 39 30 39 37 64 34 66 36 61 36 66 33 33 62 62 31 64 66 64 37 63 37 62 63 31 35 31 32 32 32 37 61 63
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [Packed__AssemblyInvoke]]
signature = 67 65 74 5F 45 6E 74 72 79 50 6F 69 6E 74
ep_only = false
; src=0netdbg/Detect-It-Easy

[Unknown Packer [ReactOS_cmd_valid]]
signature = 43 6F 70 79 72 69 67 68 74 20 28 43 29 20 31 39 39 34 2D 31 39 39 38 20 54 69 6D 20 4E 6F 72 6D 61 6E 20 61 6E 64 20 6F 74 68 65 72 73
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [ReactOS_cmd_valid]]
signature = 45 72 69 63 20 4B 6F 68 6C 20 61 6E 64 20 6F 74 68 65 72 73
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [ReactOS_cmd_valid]]
signature = 52 65 61 63 74 4F 53 20 43 6F 6D 6D 61 6E 64 20 50 72 6F 63 65 73 73 6F 72
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [ReactOS_cmd_valid]]
signature = 52 65 61 63 74 4F 53 20 4F 70 65 72 61 74 69 6E 67 20 53 79 73 74 65 6D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [Suspicious_FLEngine_Runtime_Evasion_Carrier]]
signature = 42 6C 65 6E 64 32 44 2E 64 6C 6C
ep_only = false
; src=Hasslius/flengine-loader-threat-analysis

[Unknown Packer [Suspicious_FLEngine_Runtime_Evasion_Carrier]]
signature = 51 75 69 63 6B 46 6F 6E 74 43 61 63 68 65 5F 78 36 34 2E 64 6C 6C
ep_only = false
; src=Hasslius/flengine-loader-threat-analysis

[Unknown Packer [Suspicious_FLEngine_Runtime_Evasion_Carrier]]
signature = 64 73 70 5F 69 70 70 76 32 5F 78 36 34 2E 64 6C 6C
ep_only = false
; src=Hasslius/flengine-loader-threat-analysis

[Unknown Packer [WCE_Modified_1_1014]]
signature = 4C 53 41 53 53 2E 45 58 45
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [WCE_Modified_1_1014]]
signature = 55 73 69 6E 67 20 57 43 45 20
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [emotet_packer]]
signature = 31 32 33 45 45 72 72 72 74 6F 6F 6C 73 2E 70 64 62
ep_only = false
; src=fr0gger/unprotect

[Unknown Packer [emotet_packer]]
signature = 67 47 45 57 5C 46 3F 3F 3F 2F 2E 70 64 62
ep_only = false
; src=fr0gger/unprotect

[Unknown Packer [hancitor_packed]]
signature = 68 83 05 00 00 68 ?? ?? ?? ?? 6a 00 ff 15
ep_only = false
; src=gemesa/threat-detection-rules

[Unknown Packer [hancitor_packed]]
signature = 68 83 05 00 00 8d 54 24 34 52 ff 15
ep_only = false
; src=gemesa/threat-detection-rules

[Unknown Packer [hancitor_packed]]
signature = 68 88 0e 00 00 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? e8
ep_only = false
; src=gemesa/threat-detection-rules

[Unknown Packer [remsec_packer_A]]
signature = 69 C? AB 00 00 00 41 81 C? CD 2B 00 00 41 F7 E? 41 C1 E? 0D 45 69 C? 85 CF 00 00 41 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [remsec_packer_B]]
signature = 48 8B 05 ?? ?? ?? ?? 48 89 44 24 ?? 48 8B 05 ?? ?? ?? ?? 48 8D 4C 24 ?? 48 89 44 24 ?? 48 8D 84 24 ?? ?? 00 00 44 88 6? 24 ?? 48 89 44 24 ?? 48 8D 84 24 ?? ?? 00 00 C7 44 24 ?? 0? 00 00 00 2B ?8 48 89 ?C 24 ?? 44 89 6? 24 ?? 83 C? 08 89 ?C 24 ?? 41 FF D? 8D 88 00 00 00 3A
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [sig_238_listip]]
signature = 45 52 52 4F 52 20 4E 6F 2E 32 21 21 21 20 50 72 6F 67 72 61 6D 20 54 65 72 6D 69 6E 61 74 65 2E
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [sig_238_listip]]
signature = 45 52 52 4F 52 21 21 21 20 42 61 64 20 68 6F 73 74 20 6C 6F 6F 6B 75 70 2E 20 50 72 6F 67 72 61 6D 20 54 65 72 6D 69 6E 61 74 65 2E
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [sig_238_listip]]
signature = 4C 6F 63 61 6C 20 43 6F 6D 70 75 74 65 72 20 4E 61 6D 65 3A 20 25 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [sig_238_listip]]
signature = 4C 6F 63 61 6C 20 48 6F 73 74 20 4E 61 6D 65 3A 20 25 73
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [sig_238_listip]]
signature = 4C 6F 63 61 6C 20 49 50 20 41 64 72 65 73 73 3A 20 25 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [sig_238_listip]]
signature = 50 61 63 6B 65 64 20 62 79 20 65 78 65 33 32 70 61 63 6B 20 31 2E 33 38
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Unknown Packer [sig_238_webget]]
signature = 47 45 54 20 41 20 48 54 54 50 2F 31 2E 30
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [sig_238_webget]]
signature = 50 61 63 6B 65 64 20 62 79 20 65 78 65 33 32 70 61 63 6B
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [xdedic_packed_syscan]]
signature = 53 79 73 53 63 61 6E 2E 65 78 65
ep_only = false
; src=PinDemonium/PinDemonium

[Unknown Packer [yzpack]]
signature = 2E 79 7A 70 61 63 6B 32
ep_only = false
; src=jeffli678/unipacker

[Unknown Protector (*** Protector v1.1.11 (DDeM->PE Engine v0.9, DDe)]
signature = 535156E8000000005B81EB081000008DB334100000B9F3030000BA63172AEE311683C6
; src=nop-74/unpackers

[Unknown Protector (AT4RE Protector v1.0 -> * Signed by Solenij)]
signature = 0F3133C903C8EB58E8DD000000894DFC89F25E568B4A5483C118F3A48D82F80000000FB74A06FF75FC5051E892000000FF75FCFFB280000000E81C0000006800
; src=nop-74/unpackers

[Unknown Protector (Alex Protector V2.0)]
signature = 609CE8000000005E81C61E000000BB270300008106BD05EE1183C6044B0BDB0F85EEFFFFFFE05B72D643FA11EEA07BFF024E4112D946E515B52EF6FAEF43FA11
; src=skylly3/CoolDumpper

[Unknown Protector (Alex Protector v1.0 -> Ale)]
signature = 60E8000000005D81ED06104000E824000000EB01E9
; src=nop-74/unpackers

[Unknown Protector (CRYPToCRACk's PE Protector v0.9.3 -> Lucas Fleis)]
signature = 5B81E300FFFFFF66813B4D5A75338BF303733C813E5045000075260FB746188BC869C0AD0B0000F7E02DAB5D414B69C9DEC0000003C1750983EC040F85DD00000081EB0001000075BE9072????????000000000000
; src=nop-74/unpackers

[Unknown Protector (Copy Protector v2.0)]
signature = E9J1J1505351521E0657E8????5F83EF??B4??1E0E1F
; src=wolfram77web/app-peid

[Unknown Protector (Eagle Protector V2.X -> AntiDebugLIB * Sign.By.f)]
signature = 000000004B65726E656C33322E646C6C005573657233322E646C6C0041647641706933322E646C6C004F6C6561757433322E646C6C0047646933322E646C6C004F6C6533322E646C6C00436F6D43746C33322E646C
ep_only = false
; src=nop-74/unpackers

[Unknown Protector (Elemental Protector -> Private * Sign.By.fly * 2)]
signature = EB01??47EB01??E804000000??EB06??FF0424C3??EB01??8D8705100000EB01??2B4004EB01??816810804AD7D9EB01??817034948B03B0EB01??81401C217BA588EB01??817008A554F725EB01??8170381F4B817AEB01??817014140769CDEB01??81400424E2958EEB01??81403C896A1A2EEB01??E804000000??EB06????????????EB01??816828FC9EF374EB01??8140209616EB07EB01??81288D016569EB01??816818D885FF79EB01??816830B1592318EB01??81400C843FD24BEB01??817024367D5759EB01??81402CA97DCDBDEB01??EB01??E80200000000005866C70058C3EBF6
ep_only = false
; src=nop-74/unpackers

[Unknown Protector (GHF Protector (pack) / GPc)]
signature = 6068????????B8????????FF1068????????50B8????????FF106800A000006A40FFD08905????????89C7BE????????60FCB28031DBA4B302E86D00000073
; src=nop-74/unpackers

[Unknown Protector (Gamehouse Media Protector Version Unknow)]
signature = 68????????6A00FF15????????50FF15??????00000000000000
; src=nop-74/unpackers

[Unknown Protector (IcebergLock Protector V3.10.1.36 -> Iceberg Soft)]
signature = E8D7FFFFFF????????????????????????????????????????????????????01000072F9C38D4000558BEC33C055??????????64FF3064892033C05A5959648910??????????C3E950CDFDFFEBF85DC31E0000
; src=nop-74/unpackers

[Unknown Protector (IcebergLock Protector V3.10.1.41 -> Iceberg Soft)]
signature = E8D7FFFFFF??????????????????????????????????????????????????????????????????????558BEC33C05568????????64FF3064892033C05A595964891068????????C3E9????????EBF85DC3
; src=nop-74/unpackers

[Unknown Protector (Password Protector (c) MiniSoft 1992)]
signature = E9J1J1060E0E071FE800005B83EB08BA270103D3E83C02BAEA
; src=wolfram77web/app-peid

[Unknown Protector (Private exe Protector 4.1.2 (ASL))]
signature = EB08????00000000000074009CC70424????????64FF3500000000??????????????????????????????????????????????
; src=Noah0115/TRAILER-Dev

[Unknown Protector (Private exe Protector 4.1.2 (ASL))]
signature = EB08????00000000000074009CC70424????????64FF3500000000????EP_ONLY=TRUE
; src=neoz/peid-rs

[Unknown Protector (Private exe Protector V3.07 -> SetiSoft Team * S)]
signature = 40000000????????????????0000000000000000000000000000000000000000000000000000000000000000????????????????0000000000000000????????180000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000??????002E??????????????????????00100000????????????????????????????????????????200000602E
ep_only = false
; src=nop-74/unpackers

[Unknown Protector (Program Protector XP v1.)]
signature = E8????????5883D80589C381C3????????8B4364
; src=nop-74/unpackers

[Unknown Protector (SLVc0de Protector 1.12)]
signature = E80000000058C600EBC6
; src=skylly3/CoolDumpper

[Unknown Protector (SVK Protector v1.32 (Eng) -> Pavol Cerve)]
signature = 60E8000000005D81ED06000000EB05B80636420064A023000000EB03C784E884C0EB03C784E97567B9490000008DB5C50200005680064446E2FA8B8DC10200005E55516A0056FF950C610000595D4085C0753C803E00740346EBF846E2E38BC58B4C24202B85BD0200008985B902000080BDB40200000175068B8D0C610000898DB50200008D850E0300008BDDFFE05568101000008D85B4000000508D85B4010000506A00FF95186100005D6AFFFF95106100004465627567676572206F7220746F6F6C20666F72206D6F6E69746F72696E6720646574656374656421212100000000000000000000000000000000000000000000000000000000000000
; src=nop-74/unpackers

[Unknown Protector (SVK Protector v1.3x (Eng) -> Pavol Cerve)]
signature = 60E8000000005D81ED06000000EB05B8????420064A023000000EB03C784E884C0EB03C784E97567B9490000008DB5C50200005680064446E2FA8B8DC10200005E55516A0056FF950C610000595D4085C0753C803E00740346EBF846E2E38BC58B4C24202B85BD0200008985B902000080BDB40200000175068B8D0C610000898DB50200008D850E0300008BDDFFE05568101000008D85B4000000508D85B4010000506A00FF95186100005D6AFFFF95106100004465627567676572206F7220746F6F6C20666F72206D6F6E69746F72696E6720646574656374656421212100000000000000000000000000000000000000000000000000000000000000
; src=nop-74/unpackers

[Unknown Protector (SVK-Protector v1.05)]
signature = 60EB03C784E8EB03C7849AE8000000005D81ED10000000EB03C784E964A023000000
; src=nop-74/unpackers

[Unknown Protector (SVK-Protector v1.1)]
signature = 60E8????????5D81ED06??????64A0
; src=nop-74/unpackers

[Unknown Protector (SVK-Protector v1.3)]
signature = 60E8000000005D81ED06000000EB05B80636420064A0
; src=nop-74/unpackers

[Unknown Protector (SVK-Protector v1.3x - sign by skylly)]
signature = 60E8000000005D81ED06000000EB05B89D42430064A023
; src=skylly3/CoolDumpper

[Unknown Protector (SVK-Protector v1.43 -> www.anticracking.sk)]
signature = 784E884C0EB03C784E97567B9490000008DB5C5020000506
; src=nop-74/unpackers

[Unknown Protector (SVK-Protector v1.43 -> www.anticracking.sk)]
signature = 784E884C0EB03C784E97567B9490000008DB5C502000056
; src=neoz/peid-rs

[Unknown Protector (SVK-Protector v1.43?? - sign by skylly)]
signature = 60E8000000005D81ED06000000EB05B849DC??0564A023000000EB03C784E884C0EB03C784E97567B9490000008DB5C50200005680064446E2FA8B8DC10200005E55516A0056FF95
; src=skylly3/CoolDumpper

[Unknown Protector (SVK-Protector v1.43ע���)]
signature = 60E8000000005D81ED06000000EB05B849DCCE0564A023
; src=skylly3/CoolDumpper

[Unknown Protector (SVK-Protector v1.43�ƽ��)]
signature = 60E8000000005D81ED06000000EB05B849DCF46664A023
; src=skylly3/CoolDumpper

[Unknown Protector (SVK-Protector v1.43������)]
signature = 60E8000000005D81ED06000000EB05B8930BF36664A023
; src=skylly3/CoolDumpper

[Unknown Protector (Special EXE Pasword Protector v1.01 (Eng) -> Pav)]
signature = 60E8000000005D81ED0600000089AD8C0100008BC5
; src=nop-74/unpackers

[Unknown Protector (Special EXE Pasword Protector v1.01 (Eng) -> Pav)]
signature = 60E8000000005D81ED0600000089AD8C0100008BC52B85FE7500008985
; src=nop-74/unpackers

[Unknown Protector (Special EXE Pasword Protector v1.01 (Eng) -> Pav)]
signature = 60E8000000005D81ED0600000089AD8C0100008BC52B85FE75000089853E7700008D95C67700008D8DFF77000055680020000051526A00FF95047A00005D6A00FF95FC7900008D8D607800008D9585010000556800040000526A005150FF95087A00005D8DB53F7800006A006A006A0056FF950C7A00000BC00F84FE00000056FF95107A000056FF95147A000080BD3E7800000074D433D28BBD3E7700008D851D0200008985427700008D85490200008985467700008D85EB75000089854A7700008B84D52476000003F88B8CD5287600003B853677000060741F8DB5BD020000FFD685D275116087FE8DBD15780000B908000000F3A561EB158D859F02
; src=nop-74/unpackers

[Unknown Protector (TheHyper's protector -> TheHyper (h))]
signature = 558BEC83EC148BFCE814000000????0101????0101??????00????0101??????015EE80D0000006B65726E656C33322E646C6C008B4604FF108BD8E80D0000005669727475616C416C6C6F6300538B06FF108907E8
; src=nop-74/unpackers

[Unknown Protector (VcAsm Protector V1.0X-> VcAs)]
signature = 558BEC6AFF68????????68????????64A1000000005064892500000000E8030000
; src=nop-74/unpackers

[Unknown Protector (Vcasm Protector V1.X -> vcas)]
signature = EB??5B5650726F74656374
; src=nop-74/unpackers

[Unknown Protector (Vcasm-Protector 1.)]
signature = 558BEC6AFF68??????0068??????0064A1000000005064892500000000E803000000C7840058EB01E983C00750C3FF35E803000000C7840058EB01E983C00750C3FF35E807000000C78383C013EB0B58EB02CD2083C002EB01E950C3E8B904000000E81F000000EBFAE816000000E9EBF8000058EB090F25E8F2FFFFFF0FB94975F1EB05EBF9EBF0D6EB010F31F0EB0C33C8EB03EB090F59740575F851EBF1E8160000008B5C240C8BA3C4000000648F050000000083C404EB1464FF35000000006489250000000033C999F7F1E9E8050000000F01EB05E8EBFB000083C404B904000000E81F000000EBFAE816000000E9EBF8000058EB090F25E8F2FFFFFF0F
; src=nop-74/unpackers

[Unknown Protector (Vcasm-Protector 1.0e -> vcas)]
signature = EB0A5B5650726F74656374
; src=nop-74/unpackers

[Unknown Protector (Vcasm-Protector 1.1 - 1.2 -> vcas)]
signature = EB0B5B5650726F74656374
; src=nop-74/unpackers

[Unknown Protector (Vir Protector 0.1)]
signature = E903000000??????83EC??E89CFAFFFF89
; src=skylly3/CoolDumpper

[Unknown Protector (Xtreme-Protector v1.0)]
signature = E9????00000000000000
; src=nop-74/unpackers

[Unknown Protector (ZCode Win32/PE Protector v1.0)]
signature = E912000000????????????????????????E9FBFFFFFFC368????????64FF
; src=nop-74/unpackers

[Upack (UPack v0.24 - v0.37)]
signature = 0BC00F84????0000E9????????5DEB
; src=salmanmallah/packerscope

[Upack (UPack/WinUpack v0.39)]
signature = BE????????AD8BF895AD91F3A5AD
; src=salmanmallah/packerscope

[Upack (Upack 0.10 - 0.12 beta -> Dwin)]
signature = BE48014000AD8BF895A533C033C9AB48ABF7D8B104F3ABC1E00AB5??F3ABAD509751AD87F5588D54865CFFD5725A2C037302B0003C0772022C03500FB65FFF
; src=nop-74/unpackers

[Upack (Upack 0.10 - 0.12 beta -> Dwing)]
signature = BE48014000AD8BF895A533C033C9AB48ABF7D8B104F3ABC1E00A
ep_only = false
; src=nop-74/unpackers

[Upack (Upack 0.12 beta-->Dwin)]
signature = BE48014000AD??????A5??C033C9??????????????F3AB????0A????????AD509751??87F5588D54865C??D572??????????????????????????????B65FFF
; src=nop-74/unpackers

[Upack (Upack 0.1x / 0.20 / 0.21 / 0.24 beta -> Dwing)]
signature = BE00014000AD8BF8
; src=nop-74/unpackers

[Upack (Upack 0.1x / 0.20 / 0.21 / 0.24 beta -> Dwing)]
signature = BE?8014000AD8BF8????????????
; src=skylly3/CoolDumpper

[Upack (Upack 0.20 beta -> Dwin)]
signature = BE88014000AD8BF895A533C033C9AB48ABF7D8B104F3ABC1E00AB5??F3ABAD509751588D54855CFF16725A2C037302B0003C0772022C03500FB65FFFC1E3
; src=nop-74/unpackers

[Upack (Upack 0.20 beta -> Dwing)]
signature = BE88014000AD8BF895A533C033C9AB48ABF7D8B104F3ABC1E00A
ep_only = false
; src=nop-74/unpackers

[Upack (Upack 0.21 beta -> Dwin)]
signature = BE88014000AD8BF86A0495A533C0AB48ABF7D859F3ABC1E00AB5??F3ABAD509751588D54855CFF16725A2C037302B0003C0772022C03500FB65FFFC1E3??B3
; src=nop-74/unpackers

[Upack (Upack 0.21 beta -> Dwing)]
signature = BE88014000AD8BF86A0495A533C0AB48ABF7D859F3ABC1E00AB5
ep_only = false
; src=nop-74/unpackers

[Upack (Upack 0.22 - 0.23 beta -> Dwin)]
signature = 6A07BE88014000AD8BF85995F3A5ADB5??F3ABAD509751588D54855CFF1672592C037302B0003C0772022C03500FB65FFFC1E3??B3008D1C5B8D9C9D0C1000
; src=nop-74/unpackers

[Upack (Upack 0.22 - 0.23 beta -> Dwin)]
signature = ??????????????AD8BF85995F3A5ADB5??F3ABAD509751588D54855CFF1672??2C037302B0003C0772022C03500FB65FFFC1E3??B3008D1C5B8D9C9D0C1000
; src=nop-74/unpackers

[Upack (Upack 0.22 - 0.23 beta -> Dwing)]
signature = ??????????????AD8BF85995F3A5ADB5??F3ABAD509751588D54
ep_only = false
; src=nop-74/unpackers

[Upack (Upack 0.24 - 0.27 beta / 0.28 alpha -> Dwin)]
signature = BE88014000AD8BF895AD91F3A5ADB5??F3ABAD509751588D54855CFF1672572C037302B0003C0772022C03500FB65FFFC1E3??B3008D1C5B8D9C9D0C100000
; src=nop-74/unpackers

[Upack (Upack 0.24 - 0.27 beta / 0.28 alpha -> Dwing)]
signature = BE88014000AD8BF895AD91F3A5ADB5??F3ABAD509751588D5485
ep_only = false
; src=nop-74/unpackers

[Upack (Upack V0.10-V0.12 -> Dwing * Sign.By.fly * 20080)]
signature = BE????????AD8BF895A533C033C9AB48ABF7D8B104F3ABC1E00AB5??F3ABAD509751AD87F5588D54865CFFD5725A2C037302B0003C0772022C03500FB65FFFC1E3??B3008D1C5B8D9C9E0C100000B00167E3298BD7
; src=nop-74/unpackers

[Upack (Upack V0.1X-V0.2X -> Dwin)]
signature = BE8801????AD8BF8
; src=nop-74/unpackers

[Upack (Upack V0.20 -> Dwing * Sign.By.fly * 20080321)]
signature = BE????????AD8BF895A533C033C9AB48ABF7D8B104F3ABC1E00A????F3ABAD509751588D54855CFF16725A2C037302B0003C0772022C03500FB65FFFC1????B3008D1C5B8D9C9D0C100000B00167E3298BD72B550C
; src=nop-74/unpackers

[Upack (Upack V0.21 -> Dwing * Sign.By.fly * 20080321)]
signature = BE????????AD8BF86A0495A533C0AB48ABF7D859F3ABC1E00A????F3ABAD509751588D54855CFF16725A2C037302B0003C0772022C03500FB65FFF??????B3008D1C5B8D9C9D0C100000B00167E3298BD72B550C8A
; src=nop-74/unpackers

[Upack (Upack V0.22-V0.23 -> Dwing * Sign.By.fly * 20080)]
signature = 6A07BE????????AD8BF85995F3A5AD????F3ABAD509751588D54855CFF1672592C037302B0003C0772022C03500FB65FFF??????B3008D1C5B8D9C9D0C100000B001E3298BD72B550C8A2A33D284E90F95C652FEC6
; src=nop-74/unpackers

[Upack (Upack V0.24-V0.28 -> Dwing * Sign.By.fly * 20080)]
signature = BE????????AD8BF895AD91F3A5AD????F3ABAD509751588D54855CFF1672572C037302B0003C0772022C03500FB65FFF??????B3008D1C5B8D9C9D0C100000B001E3298BD72B550C8A2A33D284E90F95C652FEC68A
; src=nop-74/unpackers

[Upack (Upack V0.28-V0.399 -> Dwing * Sign.By.fly * 2008)]
signature = 60E809000000????????E90602000033C95E870EE3F42BF18BDEAD2BD8AD03C35097AD91F3A55EAD5691011EADE2FBAD8D6E10015D008D7D1CB51CF3AB5EAD53505197588D54855CFF1672572C037302B0003C0772
; src=nop-74/unpackers

[Upack (Upack V0.32 -> Dwing * Sign.By.fly * 20080321)]
signature = BE????????????????????????????????????????????8D54855CFF1672572C037302????3C0772022C03500FB65FFF??????????8D1C5B8D9C9D0C100000B001E3298B
ep_only = false
; src=nop-74/unpackers

[Upack (Upack V0.33-V0.34 -> Dwing * Sign.By.fly * 20080)]
signature = 5751588D548358FF16725C2C037302B0003C0772022C03500FB66FFFC1ED??C1E5088D6C6D008DACAB08100000B001E32A8BD72B53088A2A33D284E90F95C652FEC68AD08D549500FF165A9F12C0D0E9740E9E1AF2
ep_only = false
; src=nop-74/unpackers

[Upack (Upack V0.35 -> Dwing * Sign.By.fly * 20080321)]
signature = 588D548358FF16725C2C037302B0003C0772022C03500FB66FFF????????????8D6C6D008DACAB08100000B001E32A8BD72B53088A2A33D284E90F95C652FEC68AD08D549500FF165A9F12C0D0E9740E9E1AF274E3
ep_only = false
; src=nop-74/unpackers

[Upack (Upack V0.36 -> Dwin)]
signature = BE????????FF36E9C30000
; src=nop-74/unpackers

[Upack (Upack V0.36 -> Dwing * Sign.By.fly * 20080321)]
signature = 588D548358FF16725C2C037302B0003C0772022C03500FB66FFF??????C1E5088D6C6D008DACAB08100000B001E32A8BD72B53088A2A33D284E90F95C652FEC68AD08D549500FF165A9F12C0D0E9740E9E1AF274E3
ep_only = false
; src=nop-74/unpackers

[Upack (Upack V0.38 -> Dwing * Sign.By.fly * 20080321)]
signature = 588D548358FF16725B2C037302B0003C0772022C03500FB66FFF??????69ED000C00008DAC2B08100000B001E32A8BD72B53088A2A33D284E90F95C652FEC68AD08D549500FF165A9F12C0D0E9740E9E1AF274E3B4
ep_only = false
; src=nop-74/unpackers

[Upack (Upack V0.39-V0.399 -> Dwing * Sign.By.fly * 2008)]
signature = 588D548358FF16724F04FD1AD222C23C0773F6500FB66FFF??????6669ED00038DACAB0810000057B001E31F2B7B08840F0F95C4FEC48D548500FF1612C0D0E9740E2AE080E40175E633C9B501FF565033C95FE9F2
ep_only = false
; src=nop-74/unpackers

[Upack (Upack V0.3X -> Dwin)]
signature = 60E809000000??????????????????33C95E87
; src=nop-74/unpackers

[Upack (Upack v0.10 - v0.12Beta -> Sign by hot_UN)]
signature = BE4801??????????95A533
; src=nop-74/unpackers

[Upack (Upack v0.24 ~ v0.28alpha -> Sign by hot_UN)]
signature = BE88014000AD????95AD91F3A5
; src=nop-74/unpackers

[Upack (Upack v0.32 Beta (Patch) -> Sign by hot_UN)]
signature = BE8801????AD50??AD91F3
ep_only = false
; src=nop-74/unpackers

[Upack (Upack v0.32 Beta -> Sign by hot_UN)]
signature = BE8801????AD50????AD91F3
ep_only = false
; src=nop-74/unpackers

[Upack (Upack v0.32 Beta -> Sign by hot_UN)]
signature = BE8801????AD50??AD91??F3
ep_only = false
; src=nop-74/unpackers

[Upack (Upack v0.33 ~ v0.34 Beta -> Sign by hot_UN)]
signature = ????????59F3A583C8FF8BDFAB40AB
; src=nop-74/unpackers

[Upack (Upack v0.35 alpha -> Sign by hot_UN)]
signature = 8BF28BCA034C191C03541A
ep_only = false
; src=nop-74/unpackers

[Upack (Upack v0.36 alpha -> Sign by hot_UN)]
signature = ABE2E55D598B7668515946AD85
ep_only = false
; src=nop-74/unpackers

[Upack (Upack v0.37 beta -> Dwing)]
signature = BEB011????AD50FF7634EB7C4801????0B014C6F61644C696272617279410000181000001000000000??????0000????00100000000200000400000000003700040000000000000000??????0002000000000000??
; src=skylly3/CoolDumpper

[Upack (Upack v0.37 ~ v0.38 Beta (Strip base relocation )]
signature = 531833C0554051D3E08BEA91FF564C
ep_only = false
; src=nop-74/unpackers

[Upack (Upack v0.38 beta -> Dwing)]
signature = BEB011????AD50FF7634EB7C4801????0B014C6F61644C696272617279410000181000001000000000??????0000????00100000000200000400000000003800040000000000000000??????0002000000000000??
; src=skylly3/CoolDumpper

[Upack (Upack v0.39 final -> Sign by hot_UN)]
signature = 5610E2E3B104D3E003E88D531833C0554051D3E08BEA
ep_only = false
; src=nop-74/unpackers

[Upack (Upack v0.39 final -> Sign by hot_UN)]
signature = FF7638AD508B3EBEF0??????6A2759F3A5FF760483C8
ep_only = false
; src=nop-74/unpackers

[Upack (Upack v0.399 -> Dwing)]
signature = BEB011????AD50FF7634EB7C4801????0B014C6F61644C696272617279410000181000001000000000??????0000????00100000000200000400000000003A00040000000000000000??????0002000000000000??
; src=skylly3/CoolDumpper

[Upack (Upack_Patch -> Sign by hot_UN)]
signature = 813A00000002000000
; src=nop-74/unpackers

[Upack (Upack_Unknown (DLL ???) -> Sign by hot_UN)]
signature = 60E80900000017CD0000E906
; src=nop-74/unpackers

[Upack [OtherTools_servu]]
signature = 55 70 61 63 6B 42 79 44 77 69 6E 67 40
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Upack [upack]]
signature = 0B 01 ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 18 10 00 00 10 00 00 00 ?? ?? ?? ?? ?? ?? ?? ?? 00 10 00 00 00 02 00 00
ep_only = false
; src=jeffli678/unipacker

[V8 JSC [APT_FIN7_Strings_Aug18_1]]
signature = 20 77 3D 77 73 63 40 72 69 70 74 20 2F 62 20
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [APT_FIN7_Strings_Aug18_1]]
signature = 26 26 63 61 6C 6C 20 25 61 30 31 25 25 61 30 32 25 20 2F 65 3A 6A 73 63 72 69 70 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [APT_FIN7_Strings_Aug18_1]]
signature = 77 73 63 72 69 70 74 2E 65 78 65 20 2F 2F 62 20 2F 65 3A 6A 73 63 72 69 70 74 20 25 54 45 4D 50 25
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [APT_WEBSHELL_HAFNIUM_Chopper_WebShell]]
signature = 3C 73 63 72 69 70 74 20 6C 61 6E 67 75 61 67 65 3D 22 4A 53 63 72 69 70 74 22 20 72 75 6E 61 74 3D 22 73 65 72 76 65 72 22 3E 66 75 6E 63 74 69 6F 6E 20 50 61 67 65 5F 4C 6F 61 64 28 29 7B 65 76 61 6C 28 52 65 71 75 65 73 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [APT_WEBSHELL_HAFNIUM_Chopper_WebShell]]
signature = 70 72 6F 74 65 63 74 65 64 20 76 6F 69 64 20 50 61 67 65 5F 4C 6F 61 64 28 6F 62 6A 65 63 74 20 73 65 6E 64 65 72 2C 20 45 76 65 6E 74 41 72 67 73 20 65 29 7B 53 79 73 74 65 6D 2E 49 4F 2E 53 74 72 65 61 6D 57 72 69 74 65 72 20 73 77 20 3D 20 6E 65 77 20 53 79 73 74 65 6D 2E 49 4F 2E 53 74 72 65 61 6D 57 72 69 74 65 72 28 52 65 71 75 65 73 74 2E 46 6F 72 6D 5B 22 70 22 5D 20 2C 20 66 61 6C 73 65 2C 20 45 6E 63 6F 64 69 6E 67 2E 44 65 66 61 75 6C 74 29 3B 73 77 2E 57 72 69 74 65 28 52 65 71 75 65 73 74 2E 46 6F 72 6D 5B 22 66 22 5D 29 3B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [APT_WEBSHELL_HAFNIUM_Chopper_WebShell]]
signature = 72 75 6E 61 74 3D 22 73 65 72 76 65 72 22 3E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [APT_WebShell_AUS_JScript_3]]
signature = 2E 49 74 65 6D 5B 22 5B 70 61 73 73 77 6F 72 64 5D 22 5D 29 29 2C 22 75 6E 73 61 66 65 22 29 3B 7D
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [APT_WebShell_AUS_JScript_3]]
signature = 3C 25 40 20 50 61 67 65 20 4C 61 6E 67 75 61 67 65 3D 22 4A 73 63 72 69 70 74 22 20 76 61 6C 69 64 61 74 65 52 65 71 75 65 73 74 3D 22 66 61 6C 73 65 22 25 3E 3C 25 74 72 79 7B 65 76 61 6C 28 53 79 73 74 65 6D 2E 54 65 78 74 2E 45 6E 63 6F 64 69 6E 67 2E 55 54 46 38 2E 47 65 74 53 74 72 69 6E 67 28 43 6F 6E 76 65 72 74 2E 46 72 6F 6D 42 61 73 65 36 34 53 74 72 69 6E 67
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [AsyncRAT_JS_Dropper]]
signature = 4D 53 58 4D 4C 32 2E 58 4D 4C 48 54 54 50
ep_only = false
; src=phglinh05/NT230_llm-malware-deobfuscation

[V8 JSC [AsyncRAT_JS_Dropper]]
signature = 57 53 63 72 69 70 74 2E 53 68 65 6C 6C
ep_only = false
; src=phglinh05/NT230_llm-malware-deobfuscation

[V8 JSC [EquationGroup_jscan]]
signature = 24 73 63 61 6E 74 68 20 3D 20 24 73 63 61 6E 74 68 20 2E 20 22 20 2D 73 20 22 20 2E 20 24 73 63 61 6E 74 68 72 65 61 64 73 3B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [EquationGroup_jscan]]
signature = 70 72 69 6E 74 20 22 6A 61 76 61 20 2D 6A 61 72 20 6A 73 63 61 6E 6E 65 72 2E 6A 61 72 24 73 63 61 6E 74 68 24 6C 69 73 74 5C 6E 22 3B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [FIN7_Backdoor_Aug17]]
signature = 73 63 68 74 61 73 6B 73 20 2F 43 72 65 61 74 65 20 2F 66 20 2F 74 6E 20 22 47 6F 6F 67 6C 65 55 70 64 61 74 65 54 61 73 6B 4D 61 63 68 69 6E 65 53 79 73 74 65 6D 22 20 2F 74 72 20 22 77 73 63 72 69 70 74 2E 65 78 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [FIN7_Backdoor_Aug17]]
signature = 77 73 63 72 69 70 74 2E 65 78 65 20 2F 2F 62 20 2F 65 3A 6A 73 63 72 69 70 74 20 43 3A 5C 55 73 65 72 73 5C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [FIN7_Backdoor_Aug17]]
signature = 77 73 63 72 69 70 74 2E 65 78 65 20 2F 62 20 2F 65 3A 6A 73 63 72 69 70 74 20 43 3A 5C 55 73 65 72 73 5C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [MAL_Fortinet_COATHANGER_Beacon]]
signature = 48 B8 47 45 54 20 2F 20 48 54 48 89 45 B0 48 B8 54 50 2F 32 0A 48 6F 73 48 89 45 B8 48 B8 74 3A 20 77 77 77 2E 67 48 89 45 C0 48 B8 6F 6F 67 6C 65 2E 63 6F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [MAL_Fortinet_COATHANGER_Files]]
signature = 2F 70 72 65 6C 6F 61 64 2E 73 6F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [MAL_Fortinet_COATHANGER_Files]]
signature = 2F 73 6D 61 72 74 63 74 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [MAL_Fortinet_COATHANGER_Files]]
signature = 2F 74 6D 70 2F 70 61 63 6B 66 69 6C 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [MAL_Xbash_JS_Sep18]]
signature = 76 61 72 20 6D 79 4F 62 6A 65 63 74 3D 20 6E 65 77 20 41 63 74 69 76 65 58 4F 62 6A 65 63 74 28
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [MAL_Xbash_JS_Sep18]]
signature = 76 61 72 20 70 61 74 68 3D 57 53 48 53 68 65 6C 6C
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [MAL_Xbash_JS_Sep18]]
signature = 77 69 6E 64 6F 77 2E 72 65 73 69 7A 65 54 6F 28 30 2C 30 29
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [WEBSHELL_ASPX_ProxyShell_Aug15]]
signature = 52 65 73 70 6F 6E 73 65 2E 52 65 64 69 72 65 63 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [WEBSHELL_ASPX_ProxyShell_Aug15]]
signature = 66 75 6E 63 74 69 6F 6E 20 67 65 74 45 72 72 6F 72 57 6F 72 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [WEBSHELL_ASPX_ProxyShell_Aug15]]
signature = 6C 61 6E 67 75 61 67 65 3D 22 4A 53 63 72 69 70 74 22
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [f3_diy]]
signature = 2E 62 6C 61 63 6B 20 7B
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [f3_diy]]
signature = 3C 25 40 4C 41 4E 47 55 41 47 45 3D 22 56 42 53 63 72 69 70 74 2E 45 6E 63 6F 64 65 22 20 43 4F 44 45 50 41 47 45 3D 22 39 33 36 22 25 3E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[V8 JSC [f3_diy]]
signature = 6F 2E 72 75 6E 20 22 66 66 22 2C 53 65 72 76 65 72 2C 52 65 73 70 6F 6E 73 65 2C 52 65 71 75 65 73 74 2C 41 70 70 6C 69 63 61 74 69 6F 6E 2C 53 65 73 73 69 6F 6E 2C 45 72 72 6F 72
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[VMProtect (VMProtect 0.7x - 0.8 -> PolyTec)]
signature = 5B20564D50726F74656374207620302E382028432920506F6C795465636820
ep_only = false
; src=nop-74/unpackers

[VMProtect (VMProtect 1.06..1.07 -> PolyTec)]
signature = 9C6068000000008B742428BF????????FC89F3033424AC00
ep_only = false
; src=nop-74/unpackers

[VMProtect (VMProtect v1.x - v2.x)]
signature = 68????????E8????????0000000000
; src=salmanmallah/packerscope

[VMProtect (VMProtect v3.0 - ASL sign - Packer ID with TAGG )]
signature = EB08??????0000000000E9??????FF??
; src=neoz/peid-rs

[VMProtect (VMProtect v3.x)]
signature = 68????????E801000000C3
; src=salmanmallah/packerscope

[VMProtect (VMProtect.BeginMutation)]
signature = NEWVMFUNCSIG(REFPTR,MODULE);
; src=sn-0w/MaMoVM--Modded-KoiVM-

[VPacker (VPacker -> ttui * ImportTable * Sign.By.fly * 20)]
signature = 00000000FFFFFFFFFFFFFFFF????????????????0000000000000000000000000000000000000000????????????????????????????????????????????????????????????????000000006B65726E656C33322E
ep_only = false
; src=nop-74/unpackers

[VPacker (vpacker 0.02.10)]
signature = 60E8????????C39000A046
; src=skylly3/CoolDumpper

[VPacker [Packer__VPacker]]
signature = 60 E8 ?? ?? ?? ?? C3 90 01 00 00 00 2C ?? 00 00 70 ?? 00 00 25
ep_only = false
; src=0netdbg/Detect-It-Easy

[Virtualized (Thinstall Virtualization Suite 3.0x - 3.300 -> T)]
signature = CCCC558BEC83C4F4FC5357568B75088B7D0CC745FC08??????33DBBA????????4333C0E81901????730E8B4DF8E82701????0245F7AAEBE9E80401????0F8296??????E8F9??????735BB904??????E80501????48
ep_only = false
; src=nop-74/unpackers

[Virtualized (Thinstall Virtualization Suite V3.104-V3.332 -> )]
signature = 9C60685374416C685468496EE80000000058BBCC1A00002BC35068????????68????????68C8000000E82CFFFFFFE9??FFFFFFCCCC558BEC83C4F4FC5357568B75088B7D0CC745FC0800000033DBBA000000804333
; src=nop-74/unpackers

[Virtualized (Thinstall Virtualization Suite V3.348-V3.350 -> )]
signature = 9C60685374416C685468496EE80000000058BB591900002BC35068????????68????????68AC000000E82CFFFFFFE9??FFFFFFCCCCCCCCCC558BEC83C4F4FC5357568B75088B7D0CC745FC0800000033DBBA000000
; src=nop-74/unpackers

[Virtualized [Intel_Virtualization_Wizard_dll]]
signature = 48 3A 5C 46 61 73 74 5C 50 6C 75 67 28 68 6B 63 6D 64 29 5C
ep_only = false
; src=PinDemonium/PinDemonium

[Virtualized [Intel_Virtualization_Wizard_dll]]
signature = 64 6C 6C 5C 52 65 6C 65 61 73 65 5C 48 69 6A 61 63 6B 44 6C 6C 2E 70 64 62
ep_only = false
; src=PinDemonium/PinDemonium

[Virtualized [Intel_Virtualization_Wizard_exe]]
signature = 68 63 63 75 74 69 6C 73 2E 44 4C 4C
ep_only = false
; src=PinDemonium/PinDemonium

[WWPack (WWPACK v3.04 ( Pack relocations ))]
signature = BE????BF????B9????8CCD81ED
ep_only = false
; src=nop-74/unpackers

[WWPack (WWPack32 v1.00, v1.11, v1.12, v1.2)]
signature = 53558BE833DBEB600D0A0D0A57575061636B33
; src=nop-74/unpackers

[Wise Installer (Wise Installer Stu)]
signature = 558BEC81EC780500005356BE04010000578D8594FDFFFF5633DB5053FF15342040008D8594FDFFFF56508D8594FDFFFF50FF15302040008B3D2C20400053536A03536A018D8594FDFFFF680000008050FFD783F8FF8945FC0F847B0100008D8590FCFFFF5056FF15282040008D8598FEFFFF50538D8590FCFFFF681030400050FF15242040005368800000006A0253538D8598FEFFFF680000004050FFD783F8FF8945F40F842F0100005353536A0253FF75FCFF15002040005353536A04508945F8FF151C2040008BF8C745FC010000008D47018B0881F94D5A9A00740881F94D5A9000750680780403740DFF45FC40817DFC008000007CDB8D4DF05351
; src=nop-74/unpackers

[Wise Installer (Wise Installer Stub v1.10.1029.)]
signature = 558BEC81EC400F00005356576A04FF15F4304000FF15743040008A088945E880F92275488A4801408945E833F684C9740E80F92274098A4801408945E8EBEE8038227504408945E880382075094080382074FA8945E88A0880F92F742B84C9741F80F93D741A8A480140EBF133F684C974D680F920
; src=nop-74/unpackers

[Wise Installer (Wise Installer Stub)]
signature = 558BEC81EC2C05000053565733F6466A048975E8FF157C304000FF15783040008BF88A0733DB3C22897DF47524EB043C22740E478A073AC3897DF475F23C2275
; src=nop-74/unpackers

[Wise Installer (Wise Installer stub)]
signature = 558BEC81EC2C0500005356576A015E6A048975E8FF1554404000FF15504040008BF8897DF48A073C220F85CC0000008A470147897DF433DB3AC3740D3C227409
; src=skylly3/CoolDumpper

[XPack (XComp/XPack V0.97-V0.98 -> JoKo * Sign.By.fly * )]
signature = 68????????9C60E8????????????????0000000000000000????????????????0000000000000000000000000000000000000000????????????????????????000000004B45524E454C33322E444C4C0000004765
; src=nop-74/unpackers

[XPack (XComp/XPack V0.97-V0.98 -> JoKo * Sign.By.fly * )]
signature = 68????????9C60E8????????????????0000000000000000????????????????0000000000000000000000000000000000000000????????????????????????????????????????000000004B45524E454C33322E
; src=nop-74/unpackers

[XPack (XComp/XPack V0.9X -> JoKo * Sign.By.fly * 200802)]
signature = AC84C07403AAEBF8E80B000000206E6F7420666F756E64005EACAA84C075FA6A0057526A00E8060000004572726F72005EACAA84C075FAE80B0000005553455233322E444C4C00FF552CE80C0000004D6573736167
ep_only = false
; src=nop-74/unpackers

[XPack (XPack 1.67 [COM])]
signature = E95300FFFDFFFBFFF9FFBC03008BE54C4CC300008BF78CC80500108EC0FCB9606DF3A5C30E2EFF3612001E06602EA11200BB06002E89078CC88ED833FFE8D4FF06B84B0050BE6A0133FFCB1E061F07E8
ep_only = false
; src=nop-74/unpackers

[XPack [WEBSHELL_Generic_OS_Strings]]
signature = 64 65 6E 6F 72 6D 61 6C 69 7A 65 28 27 2F 65 74 63 2F 73 68 61 64 6F 77
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[XPack [WEBSHELL_Generic_OS_Strings]]
signature = 68 74 74 70 3A 2F 2F 65 76 69 6C 2E 63 6F 6D 2F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[XPack [WEBSHELL_Generic_OS_Strings]]
signature = 76 69 6D 2E 6F 72 67 3E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[XPack [WEBSHELL_PHP_Base64_Encoded_Payloads]]
signature = 2F 63 6E 3D 52 65 63 69 70 69 65 6E 74 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[XPack [WEBSHELL_PHP_Base64_Encoded_Payloads]]
signature = 62 61 73 65 36 34 5F 64 65 63 6F 64 65
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[XPack [WEBSHELL_PHP_Base64_Encoded_Payloads]]
signature = 6F 70 65 6E 73 73 6C 5F 64 65 63 72 79 70 74
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Xenocode [Obfuscated__FakeSignatures]]
signature = 43 72 79 70 74 6F 4F 62 66 75 73 63 61 74 6F 72 2E 50 72 6F 74 65 63 74 65 64 57 69 74 68 43 72 79 70 74 6F 4F 62 66 75 73 63 61 74 6F 72 41 74 74 72 69 62 75 74 65
ep_only = false
; src=0netdbg/Detect-It-Easy

[Xenocode [Obfuscated__FakeSignatures]]
signature = 4E 69 6E 65 52 61 79 73 2E 4F 62 66 75 73 63 61 74 6F 72 2E 45 76 61 6C 75 61 74 69 6F 6E
ep_only = false
; src=horsicq/Detect-It-Easy

[Xenocode [Obfuscated__FakeSignatures]]
signature = 53 65 63 75 72 65 54 65 61 6D 2E 41 74 74 72 69 62 75 74 65 73 2E 4F 62 66 75 73 63 61 74 65 64 42 79 41 67 69 6C 65 44 6F 74 4E 65 74 41 74 74 72 69 62 75 74 65
ep_only = false
; src=0netdbg/Detect-It-Easy

[Xenocode [Obfuscated__FakeSignatures]]
signature = 53 6D 61 72 74 41 73 73 65 6D 62 6C 79 2E 41 74 74 72 69 62 75 74 65 73 2E 50 6F 77 65 72 65 64 42 79 41 74 74 72 69 62 75 74 65
ep_only = false
; src=horsicq/Detect-It-Easy

[Xenocode [Obfuscated__FakeSignatures]]
signature = 58 65 6E 6F 63 6F 64 65 2E 43 6C 69 65 6E 74 2E 41 74 74 72 69 62 75 74 65 73 2E 41 73 73 65 6D 62 6C 79 41 74 74 72 69 62 75 74 65 73
ep_only = false
; src=horsicq/Detect-It-Easy

[Xenocode [Obfuscated__FakeSignatures]]
signature = 58 65 6E 6F 63 6F 64 65 2E 43 6C 69 65 6E 74 2E 41 74 74 72 69 62 75 74 65 73 2E 41 73 73 65 6D 62 6C 79 41 74 74 72 69 62 75 74 65 73 2E 50 72 6F 63 65 73 73 65 64 42 79 58 65 6E 6F 63 6F 64 65
ep_only = false
; src=0netdbg/Detect-It-Easy

[Xenocode [exploit_ole_stdolelink]]
signature = 5C 6F 62 6A 63 6C 61 73 73
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Xenocode [exploit_ole_stdolelink]]
signature = 5C 6F 62 6A 64 61 74 61
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Xenocode [exploit_ole_stdolelink]]
signature = 5C 6F 6C 65 63 6C 73 69 64
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Yoda Protector (ExeJoiner 1.0 -> Yoda f2)]
signature = 68001040006804010000E8390300000500104000C6005C680401000068041140006A00E81A0300006A0068800000006A036A006A0168000000806804114000E8EC02000083F8FF0F8483020000A3081240006A0050E8E202000083F8FF0F846D020000A30C1240008BD883EB046A006A0053FF3508124000E8E30200006A00683C1240006A04681E124000FF3508124000E8C402000083EB046A006A0053FF3508124000E8B70200006A00683C1240006A04681A124000FF3508124000E89802000083EB046A006A0053FF3508124000E88B0200006A00683C1240006A046834124000FF3508124000E86C02000083EB046A006A0053FF3508124000E85F0200
; src=nop-74/unpackers

[Yoda Protector (yoda's Crypter 1.3 -> Ashkbiz Danehka)]
signature = 558BEC53565760E8000000005D81ED6C284000B95D34400081E9C62840008BD581C2C62840008D3A8BF733C0EB0490EB01C2
; src=nop-74/unpackers

[Yoda Protector (yoda's Crypter 1.3 -> Ashkbiz Danehkar)]
signature = 558BEC53565760E8000000005D81ED6C284000B95D34400081E9
ep_only = false
; src=nop-74/unpackers

[Yoda Protector (yoda's Crypter 1.3-->Ashkbiz Danehka)]
signature = 558BEC53565760E8000000005D81ED6C284000B95D3440
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector 1.0 beta -> Ashkbiz Danehka)]
signature = 558BEC53565760E8000000005D81ED4C324000E803000000EB01??B9EA47400081E9E93240008BD581C2E93240008D3A8BF733C0E80400000090EB01??E803
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector 1.02 - 1.03 -> Ashkbiz Danehka)]
signature = E803000000EB01??BB55000000E803000000EB01??E88F000000E803000000EB01??E882000000E803000000EB01??E8B8000000E803000000EB01??E8AB00
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector 1.02 - 1.03 -> Ashkbiz Danehkar)]
signature = E803000000EB01??BB55000000E803000000EB01??E88F000000
ep_only = false
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector 1.02 -> Ashkibiz Danehla)]
signature = E803000000EB01??BB55000000E803000000EB01??E88F000000E803000000EB01??E882000000E803000000EB01??E8B8000000E803000000EB01??E8AB000000E803000000EB01??83FB55E803000000EB01??752EE803000000EB01??C360E8000000005D81ED233F42008BD581C2723F420052E801000000C3C3E803000000EB01??E80E000000E8D1FFFFFFC3E803000000EB01??33C064FF30648920CCC3E803000000EB01??33C064FF306489204BCCC3E803000000EB01??33DBB93A66420081E91D4042008BD581C21D4042008D3A8BF733C0E803000000EB01??E817000000909090E9C31F000033C064FF3064892043CCC390EB01
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector 1.03.1 -> Ashkibiz Danehla)]
signature = E803000000EB01??BB55000000E803000000EB01??E88F000000E803000000EB01??E882000000E803000000EB01??E8B8000000E803000000EB01??E8AB000000E803000000EB01??83FB55E803000000EB01??752EE803000000EB01??C360E8000000005D81ED747242008BD581C2C372420052E801000000C3C3E803000000EB01??E80E000000E8D1FFFFFFC3E803000000EB01??33C064FF30648920CCC3E803000000EB01??33C064FF306489204BCCC3E803000000EB01??33DBB93FA9420081E96E7342008BD581C26E7342008D3A8BF733C0E803000000EB01??E817000000909090E9982E000033C064FF3064892043CCC390EB01
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector 1.0x-->Ashkbiz Danehka)]
signature = 558BEC535657E803000000EB
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector v1.02 (.dll,.ocx) --> Ashkbiz D)]
signature = ??????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????60E8000000005D81ED233F42008BD581C2723F420052E801000000C3C3E803000000EB01??E80E000000E8D1FFFFFFC3E803000000EB01??33C064FF30648920CCC3E803000000EB01??33C064FF306489204BCCC3E803000000EB01??33DBB93566420081E91D4042008BD581C21D4042008D3A8BF733C0E803000000EB01??E817000000909090E9BE1F000033C064FF3064892043CCC390EB01
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector v1.02 (.exe,.scr,.com) -> Ashkb)]
signature = E803000000EB01??BB55000000E803000000EB01??E88F000000E803000000EB01??E882000000E803000000EB01??E8B8000000E803000000EB01??E8AB000000E803000000EB01??83FB55E803000000EB01??752EE803000000EB01??C360E8000000005D81ED233F42008BD581C2723F420052E801000000C3C3E803000000EB01??E80E000000E8D1FFFFFFC3E803000000EB01??33C064FF30648920CCC3E803000000EB01??33C064FF306489204BCCC3E803000000EB01??33DBB93566420081E91D4042008BD581C21D4042008D3A8BF733C0E803000000EB01??E817000000909090E9BE1F000033C064FF3064892043CCC390EB01
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector v1.03.2 (.dll,.ocx) --> Ashkbiz)]
signature = ??????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????60E8000000005D81ED947342008BD581C2E373420052E801000000C3C3E803000000EB01??E80E000000E8D1FFFFFFC3E803000000EB01??33C064FF30648920CCC3E803000000EB01??33C064FF306489204BCCC3E803000000EB01??33DBB9BFA4420081E98E7442008BD581C28E7442008D3A8BF733C0E803000000EB01??E817000000909090E96329000033C064FF3064892043CCC390EB01
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector v1.03.2 (.exe,.scr,.com) -> Ash)]
signature = E803000000EB01??BB55000000E803000000EB01??E88F000000E803000000EB01??E882000000E803000000EB01??E8B8000000E803000000EB01??E8AB000000E803000000EB01??83FB55E803000000EB01??752EE803000000EB01??C360E8000000005D81ED947342008BD581C2E373420052E801000000C3C3E803000000EB01??E80E000000E8D1FFFFFFC3E803000000EB01??33C064FF30648920CCC3E803000000EB01??33C064FF306489204BCCC3E803000000EB01??33DBB9BFA4420081E98E7442008BD581C28E7442008D3A8BF733C0E803000000EB01??E817000000909090E96329000033C064FF3064892043CCC390EB01
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector v1.03.3 (.dll,.ocx) -> Ashkbiz )]
signature = 60????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????E8000000005D81ED07E240008BD581C256E2400052E801000000C3C3E803000000EB01??E80E000000E8D1FFFFFFC3E803000000EB01??33C064FF30648920CCC3E803000000EB01??33C064FF306489204BCCC3E803000000EB01??33DBB94B0C410081E901E340008BD581C201E340008D3A8BF733C0E803000000EB01??E817000000909090E99C22000033C064FF3064892043CCC3CCCCCCCC
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector v1.03.3 (.exe,.scr,.com) -> Ash)]
signature = E803000000EB01??BB55000000E803000000EB01??E88E000000E803000000EB01??E881000000E803000000EB01??E8B7000000E803000000EB01??E8AA000000E803000000EB01??83FB55E803000000EB01??752DE803000000EB01??60E8000000005D81ED07E240008BD581C256E2400052E801000000C3C3E803000000EB01??E80E000000E8D1FFFFFFC3E803000000EB01??33C064FF30648920CCC3E803000000EB01??33C064FF306489204BCCC3E803000000EB01??33DBB94B0C410081E901E340008BD581C201E340008D3A8BF733C0E803000000EB01??E817000000909090E99C22000033C064FF3064892043CCC3CCCCCCCC
; src=nop-74/unpackers

[Yoda Protector (yoda's Protector v1.0b -> Ashkbiz Danehkar (h))]
signature = 558BEC53565760E8000000005D81ED4C324000E803000000EB01??B9EA47400081E9E93240008BD581C2E93240008D3A8BF733C0E80400000090EB01??E803000000EB01??????????????????????????????????
; src=skylly3/CoolDumpper

[Yoda Protector (yoda's Protector v1.0b -> Ashkbiz Danehkar (h))]
signature = 558BEC53565760E8000000005D81ED4C324000E803000000EB01??B9EA47400081E9E93240008BD581C2E93240008D3A8BF733C0E80400000090EB01??E803000000EB01????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????????AAE2
; src=nop-74/unpackers

[Yoda Protector (yoda's pe maker 0.1)]
signature = 60E8000000005D81EDD03C4000EB05E9??000000F785??4040000100000074198B4424248B5C24303BC3770D6681384D5A75068985??4040008B85??40400003
; src=skylly3/CoolDumpper

[Yoda Protector [IISPutScannesr]]
signature = 2D 3E 20 63 6F 6D 65 2E 74 6F 2F 66 32 66 20 2A 2A 2A 2A 2A 2A 2A 2A 2A 2A 2A 2A 2A 2A
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[Yoda Protector [IISPutScannesr]]
signature = 79 6F 64 61 20 26 20 4D 2E 6F 2E 44 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[ZProtect (Zprotect V1.2.0-V1.3.0.Build.X -> lifeengines * )]
signature = 00000000000000002E74657874627373????????001000000000000000000000000000000000000000000000200000E02E74657874000000????????????????????????????????00000000000000000000000020
ep_only = false
; src=nop-74/unpackers

[aaencode [js_aaencode]]
signature = E2 94 BB E2 94 81 E2 94 BB
ep_only = false
; src=airbus-cert/minusone

[aaencode [js_aaencode]]
signature = EF BE 9F CE 98 EF BE 9F
ep_only = false
; src=airbus-cert/minusone

[aaencode [js_aaencode]]
signature = EF BE 9F CF 89 EF BE 9F
ep_only = false
; src=airbus-cert/minusone

[obfuscator.io [ChatGPT_Stealer_JSLoader_Obfuscated]]
signature = 5B 27 6E 6F 64 65 27 5D
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[obfuscator.io [ChatGPT_Stealer_JSLoader_Obfuscated]]
signature = 5B 27 73 74 61 74 65 27 5D
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[obfuscator.io [ChatGPT_Stealer_JSLoader_Obfuscated]]
signature = 66 75 6E 63 74 69 6F 6E 20 5F 30 78
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[obfuscator.io [Generic_obfuscator_io]]
signature = 72 65 74 75 72 6E 20 5F 30 78
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[obfuscator.io [Generic_obfuscator_io]]
signature = 77 68 69 6C 65 20 28 74 72 75 65 29
ep_only = false
; src=xFabiian/chatgpt-trial-stealer-analysis

[obfuscator.io [Lazarus_Dec_17_1]]
signature = 3A 3A 44 61 74 61 53 70 61 63 65 2F 53 74 6F 72 61 67 65 2F 4D 53 43 6F 6D 70 72 65 73 73 65 64 2F 54 72 61 6E 73 66 6F 72 6D 2F
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[obfuscator.io [Lazarus_Dec_17_1]]
signature = 48 48 41 20 56 65 72 73 69 6F 6E 20 34 2E
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[obfuscator.io [Lazarus_Dec_17_1]]
signature = 74 45 58 74 53 6F 66 74 77 61 72 65 00 41 64 6F 62 65 20 49 6D 61 67 65 52 65 61 64 79 71
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[obfuscator.io [MAL_JS_NPM_SupplyChain_Attack_Sep25]]
signature = 63 6F 6E 73 74 20 5F 30 78 31 31 32 66 61 38 3D 5F 30 78 31 38 30 66 3B 28 66 75 6E 63 74 69 6F 6E 28 5F 30 78 31 33 63 38 62 39
ep_only = false
; src=MalWhere-CU/Static-Analysis-Engine

[obfuscator.io [js_obfuscator_io]]
signature = 28 28 28 2E 2B 29 2B 29 2B 29 2B 24
ep_only = false
; src=airbus-cert/minusone

[tElock (tElock 0.98 -> KuNgBiM�޸İ�)]
signature = E825E4FFFF000000????????1E????0000000000000000003E????002E
; src=skylly3/CoolDumpper

[tElock (tElock 0.98 Special Build -> forgot & heXe)]
signature = E999D7FFFF000000????????AA????000000000000000000
; src=nop-74/unpackers

[tElock (tElock 0.99 - 1.0 private -> tE)]
signature = E9????FFFF000000??????????????0000000000000000
; src=nop-74/unpackers

[tElock (tElock 0.99 -> tE!)]
signature = E95EDFFFFF000000
; src=nop-74/unpackers

[tElock (tElock 0.99 -> tE)]
signature = E95EDFFFFF000000????????E5????000000000000000000
; src=nop-74/unpackers

[tElock (tElock v0.4)]
signature = C1EE00668BC9EB01EB60EB01EB9CE8000000005E83C6528BFE68790159EB01EBAC54E8035CEB
; src=nop-74/unpackers

[tElock (tElock v0.41)]
signature = 668BC08D2424EB01EB60EB01EB9CE8000000005E83C6508BFE687801????59EB01EBAC54E803??????5CEB
; src=nop-74/unpackers

[tElock (tElock v0.42  sign by linxer)]
signature = C1EE00668BC9EB01EB60EB01EB9CE8000000005E83C6528BFE687901000059EB01EBAC54E8030000005CEB08
; src=skylly3/CoolDumpper

[tElock (tElock v0.4x - v0.5)]
signature = C1EE00668BC9EB01EB60EB01EB9CE8000000005E83C6??8BFE687901????59EB
; src=nop-74/unpackers

[tElock (tElock v0.5)]
signature = C1EE00668BC9EB01EB60EB01EB9CE8000000005E83C65E8BFE68790159EB01EBAC54E8035CEB
; src=nop-74/unpackers

[tElock (tElock v0.51  sign by linxer)]
signature = C1EE00668BC9EB01EB60EB01EB9CE8000000005E83C65E8BFE687901000059EB01EBAC54E8030000005CEB08
; src=skylly3/CoolDumpper

[tElock (tElock v0.6)]
signature = E90000000060E8000000005883C0
; src=nop-74/unpackers

[tElock (tElock v0.7)]
signature = 60E8BD100000C383E200F975FA
; src=nop-74/unpackers

[tElock (tElock v0.70  sign by linxer)]
signature = 60E8BD100000C383
; src=skylly3/CoolDumpper

[tElock (tElock v0.85)]
signature = 60E802000000CD20E8000000005E2BC95874
; src=nop-74/unpackers

[tElock (tElock v0.9)]
signature = ????E802000000E800E8000000005E
; src=nop-74/unpackers

[tElock (tElock v0.9)]
signature = E925E4FFFF000000
; src=nop-74/unpackers

[tElock (tElock v0.98 -> tHE EGOiSTE (h))]
signature = E925E4FFFF000000????????????????0000000000000000????????????????????????0000000000000000????????????????0000000000000000000000000000000000000000????????00000000????????00000000????????00000000????????000000006B65726E656C33322E646C6C007573657233322E646C6C0000004765744D6F64756C6548616E646C65410000004D657373616765426F7841000000000000000000000000080000
; src=nop-74/unpackers
