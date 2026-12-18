; ======================================================================
; THANOS+ — DIE .sg compareEP deseni çıkarımı
; 1491 özgün EP deseni (PE: 1396, ELF: 95)
; Kaynak: horsicq/Detect-It-Easy + fork'ları (0netdbg, JNACHO2001, sunzu94)
; Biçim: userdb — '?X'/'X?' yarım-bayt joker (PackiD/DIE uyumlu)
; ======================================================================

[DIE (Win)Upack [packer_WinUpack.2]]
; src=DIE packer_WinUpack.2 (packer)
signature = BE ?? ?? ?? ?? AD 8B F8 95 A5 33 C0 33
ep_only = true
; format = pe

[DIE (Win)Upack [packer_WinUpack.2]]
; src=DIE packer_WinUpack.2 (packer)
signature = BE ?? ?? ?? ?? AD 8B F8 6A 04 95 A5 33 C0 AB
ep_only = true
; format = pe

[DIE (Win)Upack [packer_WinUpack.2]]
; src=DIE packer_WinUpack.2 (packer)
signature = BE ?? ?? ?? ?? AD 8B F8 95 AD 91 F3 A5 AD B5
ep_only = true
; format = pe

[DIE (Win)Upack [packer_WinUpack.2]]
; src=DIE packer_WinUpack.2 (packer)
signature = BE ?? ?? ?? ?? AD 50 FF 76 34 EB 7C 48 01
ep_only = true
; format = pe

[DIE (Win)Upack [packer_WinUpack.2]]
; src=DIE packer_WinUpack.2 (packer)
signature = 6A 07 BE ?? ?? ?? ?? AD 8B F8 59 95 F3 A5
ep_only = true
; format = pe

[DIE (Win)Upack [packer_WinUpack.2]]
; src=DIE packer_WinUpack.2 (packer)
signature = BE ?? ?? ?? ?? AD 50 ?? AD 91 F3 A5
ep_only = true
; format = pe

[DIE (Win)Upack [packer_WinUpack.2]]
; src=DIE packer_WinUpack.2 (packer)
signature = BE ?? ?? ?? ?? AD 50 ?? AD 91 ?? F3 A5
ep_only = true
; format = pe

[DIE (Win)Upack [packer_WinUpack.2]]
; src=DIE packer_WinUpack.2 (packer)
signature = BE ?? ?? ?? ?? AD 50 ?? ?? AD 91 F3 A5
ep_only = true
; format = pe

[DIE (Win)Upack [packer_WinUpack.2]]
; src=DIE packer_WinUpack.2 (packer)
signature = BE ?? ?? ?? ?? AD 50 AD 50 66 BE ?? ?? 6A ?? BF
ep_only = true
; format = pe

[DIE (Win)Upack [packer_WinUpack.2]]
; src=DIE packer_WinUpack.2 (packer)
signature = 60 E8 09 00 00 00 ?? ?? ?? ?? ?? ?? ?? ?? ?? 33 C9 5E 87 0E E3 F4
ep_only = true
; format = pe

[DIE .NET Reactor [protector_NetReactor.2]]
; src=DIE protector_NetReactor.2 (protector)
signature = 55 8B EC B9 0F 00 00 00 6A 00 6A 00 49 75 F9 51 53 56 57 B8 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE .NET Reactor [protector_NetReactor.2]]
; src=DIE protector_NetReactor.2 (protector)
signature = E8 8B FF 55 8B EC 83 EC 10
ep_only = true
; format = pe

[DIE .NET Reactor [protector_NetReactor.2]]
; src=DIE protector_NetReactor.2 (protector)
signature = E8 ?? ?? ?? ?? E9 ?? ?? ?? ?? 6A 0C 68
ep_only = true
; format = pe

[DIE .NET Reactor [protector_NetReactor.2]]
; src=DIE protector_NetReactor.2 (protector)
signature = E8 ?? ?? ?? ?? E9 ?? ?? ?? ?? 8B FF 55 8B EC 83 EC 20 8B 45 08 56 57
ep_only = true
; format = pe

[DIE 32LiTe [packer_32LiTe.2]]
; src=DIE packer_32LiTe.2 (packer)
signature = 60 06 FC 1E 07 BE ?? ?? ?? ?? 6A 04 68 ?? ?? ?? ?? 68
ep_only = true
; format = pe

[DIE ABC Cryptor [cryptor_ABC_Cryptor.2]]
; src=DIE cryptor_ABC_Cryptor.2 (cryptor)
signature = 68 FF 64 24 F0 68 58 58 58 58 90 FF D4 50 8B 40 F2 05 B0 95 F6 95 0F 85 01 81 BB FF
ep_only = true
; format = pe

[DIE ABC Cryptor [cryptor_ABC_Cryptor.2]]
; src=DIE cryptor_ABC_Cryptor.2 (cryptor)
signature = 68 FF 64 24 F0 68 58 58 58 58 90 FF D4
ep_only = true
; format = pe

[DIE ACCAStore [installer_ACCAStore.1]]
; src=DIE installer_ACCAStore.1 (installer)
signature = 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? E8 53 8B D8 33 C0 A3 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? A1
ep_only = true
; format = pe

[DIE ACProtect [protector_ACProtect.2]]
; src=DIE protector_ACProtect.2 (protector)
signature = 60 F9 50 E8 01 00 00 00 ?? 58 58 49 50 E8 01 00 00 00 ?? 58 58 79 04 66 B9 B8 72 E8 01 00 00 00
ep_only = true
; format = pe

[DIE ACProtect [protector_ACProtect.2]]
; src=DIE protector_ACProtect.2 (protector)
signature = 60 50 E8 01 00 00 00 ?? 83
ep_only = true
; format = pe

[DIE ACProtect [protector_ACProtect.2]]
; src=DIE protector_ACProtect.2 (protector)
signature = 60 E8 01 00 00 00 ?? 83 04 24 06 C3
ep_only = true
; format = pe

[DIE ACProtect [protector_ACProtect.2]]
; src=DIE protector_ACProtect.2 (protector)
signature = 60 0F 87 02 00 00 00 1B F8 E8 01 00 00 00 ?? 83 04 24 06 C3
ep_only = true
; format = pe

[DIE AHTeam EP Protector [protector_AHTeam_EP_Protector.2]]
; src=DIE protector_AHTeam_EP_Protector.2 (protector)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 60 E8 ?? ?? ?? ?? 5E B9 00 00 00 00 2B C0
ep_only = true
; format = pe

[DIE AHTeam EP Protector [protector_AHTeam_EP_Protector.2]]
; src=DIE protector_AHTeam_EP_Protector.2 (protector)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 6A 00 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? BF
ep_only = true
; format = pe

[DIE AHTeam EP Protector [protector_AHTeam_EP_Protector.2]]
; src=DIE protector_AHTeam_EP_Protector.2 (protector)
signature = 55 90 8B EC 90 6A FF 90 90
ep_only = true
; format = pe

[DIE AHTeam UPX Mutanter [tool_AHTeam_UPX_Mutanter.2]]
; src=DIE tool_AHTeam_UPX_Mutanter.2 (tool)
signature = 94 BC 61 62 4D 00 B9 ?? 00 00 00 80 34 0C ?? E2
ep_only = true
; format = pe

[DIE AHTeam UPX Mutanter [tool_AHTeam_UPX_Mutanter.2]]
; src=DIE tool_AHTeam_UPX_Mutanter.2 (tool)
signature = 94 BC ?? B9 4D 00 B9 ?? 00 00 00 80 34 0C ?? E2
ep_only = true
; format = pe

[DIE AHpacker [packer_AHpacker.2]]
; src=DIE packer_AHpacker.2 (packer)
signature = 60 68 ?? ?? ?? ?? B8 ?? ?? ?? ?? FF 10 68 ?? ?? ?? ?? 50 B8 ?? ?? ?? ?? FF 10 68 ?? ?? ?? ?? 6A 40 FF D0 89 05
ep_only = true
; format = pe

[DIE ANDpakk [packer_ANDpakk.2]]
; src=DIE packer_ANDpakk.2 (packer)
signature = 60 FC BE D4 00 40 00 BF 00 10 00 01 57 83 CD FF 33 C9 F9 EB 05 A4 02 DB 75 05 8A 1E 46 12 DB 72 F4
ep_only = true
; format = pe

[DIE ANDpakk [packer_ANDpakk.2]]
; src=DIE packer_ANDpakk.2 (packer)
signature = 60 FC BE ?? ?? ?? ?? BF ?? ?? ?? ?? 57 83 CD FF 33 C9 F9 EB 05 A4 02 DB 75 05
ep_only = true
; format = pe

[DIE ANDpakk [packer_ANDpakk.2]]
; src=DIE packer_ANDpakk.2 (packer)
signature = FC BE ?? ?? ?? ?? BF ?? ?? ?? ?? 57 83 CD FF 33 C9 F9 EB 05 A4 02 DB 75 05
ep_only = true
; format = pe

[DIE AOLSetup [installer_AOLSetup.1]]
; src=DIE installer_AOLSetup.1 (installer)
signature = 64 A1 ?? ?? ?? ?? 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 EC ?? 53 56 57
ep_only = true
; format = pe

[DIE AR Crypt Private.2.sg [AR Crypt Private.2]]
; src=DIE AR Crypt Private.2 ()
signature = B8 ?? ?? ?? ?? 50 33 C0 C3
ep_only = true
; format = pe

[DIE AR Crypt Private.2.sg [AR Crypt Private.2]]
; src=DIE AR Crypt Private.2 ()
signature = B8 60 33 DB 33 C9 B8 ?? ?? ?? ?? 3D ?? ?? ?? ?? 74
ep_only = true
; format = pe

[DIE ARDI [sfx_ARDI-SFX.1]]
; src=DIE sfx_ARDI-SFX.1 (sfx)
signature = E9 53 51 52 55 89 E5 83 EC ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? A1 ?? ?? ?? ?? 83 C0 ?? 24 FC 31 D2
ep_only = true
; format = pe

[DIE ARDI [sfx_ARDI-SFX.1]]
; src=DIE sfx_ARDI-SFX.1 (sfx)
signature = C7 05 ?? ?? ?? ?? ?? ?? ?? ?? E9 53 51 52 55 89 E5 83 EC ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? A1
ep_only = true
; format = pe

[DIE ARJSFX [sfx_ARJSFX.1]]
; src=DIE sfx_ARJSFX.1 (sfx)
signature = A1 ?? ?? ?? ?? C1 E0 ?? A3 ?? ?? ?? ?? 57 51 33 C0 BF ?? ?? ?? ?? B9 ?? ?? ?? ?? 3B CF 76 ?? 2B CF FC F3 AA 59 5F 64 67 8B 16 ?? ?? 8B 42 ?? A3
ep_only = true
; format = pe

[DIE ARJSFX [sfx_ARJSFX.1]]
; src=DIE sfx_ARJSFX.1 (sfx)
signature = 55 8B EC 83 C4 ?? E8 E8 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? 89 05 ?? ?? ?? ?? E8 ?? ?? ?? ?? 89 05
ep_only = true
; format = pe

[DIE ASDPack [packer_ASDPack.2]]
; src=DIE packer_ASDPack.2 (packer)
signature = 8B 44 24 04 56 57 53 E8 CD 01 00 00 C3
ep_only = true
; format = pe

[DIE ASProtect [protector_ASProtect.2]]
; src=DIE protector_ASProtect.2 (protector)
signature = 68 90 60 E8 5D 45 55 C3
ep_only = true
; format = pe

[DIE ASProtect [protector_ASProtect.2]]
; src=DIE protector_ASProtect.2 (protector)
signature = 68 60 E8 5D 45 55 C3
ep_only = true
; format = pe

[DIE ASProtect [protector_ASProtect.2]]
; src=DIE protector_ASProtect.2 (protector)
signature = 90 60 E8 03 00 00 00 E9 EB 04 5D 45 55 C3 E8 01 00 00 00 EB 5D BB ED FF FF FF 03 DD 81 EB 00 ?? ?? ?? 80 7D 4D 01 75 0C 8B 74 24 28 83 FE 01 89 5D 4E 75 31 8D 45 53 50 53 FF B5 E5 0B 00 00 8D 45 35 50 E9 82 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
ep_only = true
; format = pe

[DIE ASProtect [protector_ASProtect.2]]
; src=DIE protector_ASProtect.2 (protector)
signature = 60 E8 01 00 00 00 90 5D 81 ED ?? ?? ?? ?? BB ?? ?? ?? ?? 03 DD 2B 9D
ep_only = true
; format = pe

[DIE ASProtect [protector_ASProtect.2]]
; src=DIE protector_ASProtect.2 (protector)
signature = 60 E9 81 DA ?? ?? ?? ?? E8 0F BF FE 0F BF FD
ep_only = true
; format = pe

[DIE ASProtect [protector_ASProtect.2]]
; src=DIE protector_ASProtect.2 (protector)
signature = 60 E8 ?? ?? ?? ?? E9 ?? ?? ?? ?? 05 ?? ?? ?? ?? B9 ?? ?? ?? ?? AD 35 ?? ?? ?? ?? AB 49 75 F6 EB 04 5D 45 55 C3
ep_only = true
; format = pe

[DIE ASProtect [protector_ASProtect.2]]
; src=DIE protector_ASProtect.2 (protector)
signature = 60 E8 5D 45 55 81 ED ?? ?? ?? ?? C3
ep_only = true
; format = pe

[DIE ASProtect [protector_ASProtect.2]]
; src=DIE protector_ASProtect.2 (protector)
signature = 60 E8 5D 45 55 C3
ep_only = true
; format = pe

[DIE AT4RE [protector_AT4RE.2]]
; src=DIE protector_AT4RE.2 (protector)
signature = 0F 31 33 C9 03 C8 EB 0F 31 2B C1 3D ?? ?? ?? ?? 0F 83 ?? ?? ?? ?? E9 B8 ?? ?? ?? ?? 33 F6 33 DB 8A 1C 06 80 EB
ep_only = true
; format = pe

[DIE Aase Crypter [cryptor_Aase_Crypter.2]]
; src=DIE cryptor_Aase_Crypter.2 (cryptor)
signature = 55 8B EC 83 C4 F0 53 B8 A0 3E 00 10 E8 93 DE FF FF 68 F8 42 00 10 E8 79 DF FF FF 68 00 43 00 10
ep_only = true
; format = pe

[DIE AcidCrypt [cryptor_AcidCrypt.2]]
; src=DIE cryptor_AcidCrypt.2 (cryptor)
signature = 60 B9 ?? ?? ?? ?? BA ?? ?? ?? ?? BE ?? ?? ?? ?? 02 38 40 4E 75 FA 8B C2 8A 18 32 DF C0 CB
ep_only = true
; format = pe

[DIE Acronis installer [installer_Acronis_installer.1]]
; src=DIE installer_Acronis_installer.1 (installer)
signature = 6A ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? BF ?? ?? ?? ?? 8B C7 E8 ?? ?? ?? ?? 89 65 ?? 8B F4 89 3E 56 FF 15
ep_only = true
; format = pe

[DIE Acronis installer [installer_Acronis_installer.1]]
; src=DIE installer_Acronis_installer.1 (installer)
signature = 6A ?? 68 ?? ?? ?? ?? E8 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 8B 44 24 ?? 89 6C 24 ?? 8D 6C 24 ?? 2B E0 53 56 57 8B 45 ?? 89 65 ?? 50 8B 45 ?? C7
ep_only = true
; format = pe

[DIE Acronis installer [installer_Acronis_installer.1]]
; src=DIE installer_Acronis_installer.1 (installer)
signature = E8 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? 3B C7 BB ?? ?? ?? ?? 74
ep_only = true
; format = pe

[DIE Acronis installer [installer_Acronis_installer.1]]
; src=DIE installer_Acronis_installer.1 (installer)
signature = 55 8B EC 8B 45 ?? 8B 4D ?? 8B 55 ?? 83 F8 ?? 75 ?? 89 15 ?? ?? ?? ?? 89 4D ?? 89 45 ?? 89 55 ?? 5D E9
ep_only = true
; format = pe

[DIE Acronis installer [installer_Acronis_installer.1]]
; src=DIE installer_Acronis_installer.1 (installer)
signature = 8B 44 24 ?? 83 F8 ?? 8B 4C 24 ?? 8B 54 24 ?? 75 ?? 89 15 ?? ?? ?? ?? 89 4C 24 ?? 89 44 24 ?? 89 54 24 ?? E9
ep_only = true
; format = pe

[DIE Active Delivery [sfx_Active_Delivery.1]]
; src=DIE sfx_Active_Delivery.1 (sfx)
signature = 64 A1 ?? ?? ?? ?? 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 EC 60 53 56 57 89 65 ?? FF 15
ep_only = true
; format = pe

[DIE Actual Installer [installer_Actual_Installer.1]]
; src=DIE installer_Actual_Installer.1 (installer)
signature = 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? E8 53 8B D8 33 C0 A3 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? A1 ?? ?? ?? ?? A3 ?? ?? ?? ?? 33 C0 A3 ?? ?? ?? ?? 33 C0 A3 ?? ?? ?? ?? E8 ?? ?? ?? ?? BA ?? ?? ?? ?? 8B C3 E8 ?? ?? ?? ?? 5B C3
ep_only = true
; format = pe

[DIE Adobe FlashPlayer downloader [installer_Adobe_FlashPlayer_downloader.1]]
; src=DIE installer_Adobe_FlashPlayer_downloader.1 (installer)
signature = B8 ?? ?? ?? 00 50 64 FF 35 00
ep_only = true
; format = pe

[DIE Adobe [installer_Adobe_installers.1]]
; src=DIE installer_Adobe_installers.1 (installer)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 EC ?? 53 56 57 89 65 ?? FF 15
ep_only = true
; format = pe

[DIE Advanced BAT to EXE Converter [packer_Advanced_BAT_to_EXE_Converter.2]]
; src=DIE packer_Advanced_BAT_to_EXE_Converter.2 (packer)
signature = 55 8B EC 6A FF 68
ep_only = true
; format = pe

[DIE Advanced Installer [installer_Advanced_installer.1]]
; src=DIE installer_Advanced_installer.1 (installer)
signature = 55 8B EC 83 EC ?? 56 57 FF 15 ?? ?? ?? ?? 8B F0 85 F6 75 ?? 6A ?? EB ?? E8 ?? ?? ?? ?? 8A 06 3C ?? 8B 3D ?? ?? ?? ?? 75 ?? 56 FF D7
ep_only = true
; format = pe

[DIE Advanced Installer [installer_Advanced_installer.1]]
; src=DIE installer_Advanced_installer.1 (installer)
signature = E8 8B 0D ?? ?? ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B CF 74 ?? 85 CE 75 ?? E8 ?? ?? ?? ?? 8B C8 3B CF 75 ?? B9 ?? ?? ?? ?? EB
ep_only = true
; format = pe

[DIE Advanced Installer [installer_Advanced_installer.1]]
; src=DIE installer_Advanced_installer.1 (installer)
signature = 55 8B EC 83 7D ?? ?? 75 ?? E8 8B 0D ?? ?? ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B CF 74
ep_only = true
; format = pe

[DIE Advanced Installer [installer_Advanced_installer.1]]
; src=DIE installer_Advanced_installer.1 (installer)
signature = 55 8B EC 83 7D ?? ?? 75 ?? E8 ?? ?? ?? ?? FF 75 ?? FF 75 ?? FF 75 ?? E8 ?? ?? ?? ?? 83 C4 ?? 5D
ep_only = true
; format = pe

[DIE Advanced UPX Scrammbler [protector_Advanced_UPX_Scrammbler.2]]
; src=DIE protector_Advanced_UPX_Scrammbler.2 (protector)
signature = B8 ?? ?? ?? ?? B9 ?? ?? ?? ?? 80 34 08 ?? E2 FA EB
ep_only = true
; format = pe

[DIE Aeco Systems installer [installer_Aeco_installer.1]]
; src=DIE installer_Aeco_installer.1 (installer)
signature = 64 A1 ?? ?? ?? ?? 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 50 A1 ?? ?? ?? ?? 64 89 25 ?? ?? ?? ?? 8B 0D ?? ?? ?? ?? 83 EC ?? 89 01
ep_only = true
; format = pe

[DIE AegisCryptor [cryptor_AegisCryptor.2]]
; src=DIE cryptor_AegisCryptor.2 (cryptor)
signature = 60 BE ?? ?? 43 00 8D BE 00 ?? ?? FF 57 EB 0B 90 8A 06 46
ep_only = true
; format = pe

[DIE Alchemy Mindworks installer [installer_Alchemy_Mindworks_installer.1]]
; src=DIE installer_Alchemy_Mindworks_installer.1 (installer)
signature = A1 ?? ?? ?? ?? C1 E0 ?? A3 ?? ?? ?? ?? 57 51 33 C0 BF ?? ?? ?? ?? B9 ?? ?? ?? ?? 3B CF
ep_only = true
; format = pe

[DIE Alex Protector [protector_Alex_Protector.2]]
; src=DIE protector_Alex_Protector.2 (protector)
signature = 60 E8 01 00 00 00 C7 83 C4 04 33 C9 E8 01 00 00 00 68 83 C4 04 E8 01 00 00 00 68 83 C4 04
ep_only = true
; format = pe

[DIE Alex Protector [protector_Alex_Protector.2]]
; src=DIE protector_Alex_Protector.2 (protector)
signature = 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE Alloy [protector_Alloy.2]]
; src=DIE protector_Alloy.2 (protector)
signature = 9C 60 E8 02 ?? ?? ?? 33 C0 8B C4 83 C0 04 93 8B E3 8B 5B FC 81 EB ?? ?? ?? ?? 87 DD 6A 04 68 00 10 00 00 68 00 ?? 00 00 6A 00 FF 95 ?? ?? ?? ?? 0B
ep_only = true
; format = pe

[DIE Alloy [protector_Alloy.2]]
; src=DIE protector_Alloy.2 (protector)
signature = 9C 60 E8 ?? ?? ?? ?? 33 C0 8B C4 83 C0 ?? 93 8B E3
ep_only = true
; format = pe

[DIE Anskya Binder [joiner_Anskya_Binder.2]]
; src=DIE joiner_Anskya_Binder.2 (joiner)
signature = BE ?? ?? ?? ?? BB ?? ?? ?? ?? 33 ED 83 EE 04 39 2E 74 11
ep_only = true
; format = pe

[DIE Anskya NTPacker Generator [packer_Anskya_NTPacker_Generator.2]]
; src=DIE packer_Anskya_NTPacker_Generator.2 (packer)
signature = 55 8B EC 83 C4 F0 53 B8 88 1D 00 10 E8 C7 FA FF FF 6A 0A 68 20 1E 00 10 A1 14 31 00 10 50
ep_only = true
; format = pe

[DIE Anslym Crypter [cryptor_Anslym_Crypter.2]]
; src=DIE cryptor_Anslym_Crypter.2 (cryptor)
signature = 55 8B EC 83 C4 F0 53 56 B8 38 17 05 10 E8 5A 45 FB FF 33 C0 55 68 21 1C 05 10 64 FF 30 64 89 20
ep_only = true
; format = pe

[DIE AntiCrack Software Basic [protector_Anticrack_Software.2]]
; src=DIE protector_Anticrack_Software.2 (protector)
signature = 60 ?? ?? ?? ?? ?? ?? ?? ?? ?? E8 01 00 00 00 ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 00 00 ?? ?? ?? 04
ep_only = true
; format = pe

[DIE AntiDote [protector_AntiDote.2]]
; src=DIE protector_AntiDote.2 (protector)
signature = E8 BB FF FF FF 84 C0 74 2F 68 04 01 00 00 68 C0 23 60 00 6A 00 FF 15 08 10 60 00 E8 40 FF FF FF 50
ep_only = true
; format = pe

[DIE AntiDote [protector_AntiDote.2]]
; src=DIE protector_AntiDote.2 (protector)
signature = 68 69 D6 00 00 E8 C6 FD FF FF 68 69 D6 00 00 E8 BC FD FF FF 83 C4 08 E8 A4 FF FF FF 84 C0 74
ep_only = true
; format = pe

[DIE AntiDote [protector_AntiDote.2]]
; src=DIE protector_AntiDote.2 (protector)
signature = E8 E8 00 00 00 00 58 53 51 56 57 50 8B 1C 24 81
ep_only = true
; format = pe

[DIE AntiDote [protector_AntiDote.2]]
; src=DIE protector_AntiDote.2 (protector)
signature = EB 10 66 62 3A 43 2B 2B 48 4F 4F 4B 90 E9 08 32 90 90 90 90 90 90 90 90 90 90 80 7C 24 08 01
ep_only = true
; format = pe

[DIE AntiDote [protector_AntiDote.2]]
; src=DIE protector_AntiDote.2 (protector)
signature = 68 90 03 00 00 E8 C6 FD FF FF 68 90 03 00 00 E8 BC FD FF FF 68 90 03 00 00 E8 B2 FD FF FF 50
ep_only = true
; format = pe

[DIE AntiDote [protector_AntiDote.2]]
; src=DIE protector_AntiDote.2 (protector)
signature = E8 F7 FE FF FF 05 CB 22 00 00 FF E0 E8 EB FE FF FF 05 BB 19 00 00 FF E0 E8 BD 00 00 00 08 B2
ep_only = true
; format = pe

[DIE AntiDote [protector_AntiDote.2]]
; src=DIE protector_AntiDote.2 (protector)
signature = 68 95 01 00 00 E8 D0 FD FF FF 68 95 01 00 00 E8 C3 FD FF FF 68 90 03 00 00 E8 BC FD FF FF 68
ep_only = true
; format = pe

[DIE AntiDote [protector_AntiDote.2]]
; src=DIE protector_AntiDote.2 (protector)
signature = 68 ?? ?? 00 00 E8 ?? FD FF FF 68 ?? ?? 00 00 E8 ?? FD FF FF 68 90 03 00 00 E8 ?? FD FF FF
ep_only = true
; format = pe

[DIE App Encryptor [cryptor_App_Encryptor.2]]
; src=DIE cryptor_App_Encryptor.2 (cryptor)
signature = E9 97 00 00 00 5C 72 5C 6E 53 69 6C 65 6E 74 20 54 65 61 6D 20 41 70 70 20 50 72 6F 74 65 63 74 6F 72
ep_only = true
; format = pe

[DIE Armadillo [protector_Armadillo.2]]
; src=DIE protector_Armadillo.2 (protector)
signature = 55 8B EC 83 EC 0C 53 56 57 8B 45 08 50 FF 15 ?? ?? ?? ?? 83 C4 04 89 45 FC 8B 45 FC 51 B9 00 08 00 00 B9 06 00 00 00
ep_only = true
; format = pe

[DIE Armadillo [protector_Armadillo.2]]
; src=DIE protector_Armadillo.2 (protector)
signature = E8 E3 40 00 00 E9 16 FE FF FF 6A 0C 68 ?? ?? ?? ?? E8 44 15 00 00 8B 4D 08 33 FF 3B CF 76 2E 6A E0 58 33 D2 F7 F1 3B
ep_only = true
; format = pe

[DIE Armadillo [protector_Armadillo.2]]
; src=DIE protector_Armadillo.2 (protector)
signature = 83 7C 24 08 01 75 05 E8 DE 4B 00 00 FF 74 24 04 8B 4C 24 10 8B 54 24 0C E8 ED FE FF FF 59 C2 0C 00 6A 0C 68
ep_only = true
; format = pe

[DIE Arxan [protector_Arxan.2]]
; src=DIE protector_Arxan.2 (protector)
signature = 40 50 40 51 40 52 40 53 55 56 57 9C 48 83 EC 38 FC B8 01 00 00 00 B9 FF FF 00 00 E0 FE
ep_only = true
; format = pe

[DIE AtomPePacker [packer_AtomPePacker.2]]
; src=DIE packer_AtomPePacker.2 (packer)
signature = 40 53 57 48 83 EC 65 48 8B 1C 25 ?? ?? ?? ?? FF 15 ?? ?? ?? BA ?? ?? ?? ?? 41 B8 ?? ?? ?? ?? 48 8B C8
ep_only = true
; format = pe

[DIE AutoIt [format_AutoIt.3]]
; src=DIE format_AutoIt.3 (format)
signature = E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? BB ?? ?? ?? ?? 3B C7 74 ?? 85 C3 74 ?? F7 D0
ep_only = true
; format = pe

[DIE AutoPlay Media Studio [installer_AutoPlay_Media_Studio.1]]
; src=DIE installer_AutoPlay_Media_Studio.1 (installer)
signature = E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? BB ?? ?? ?? ?? 3B C7 74 ?? 85 C3 74 ?? F7 D0 A3 ?? ?? ?? ?? EB
ep_only = true
; format = pe

[DIE AutoPlay Media Studio [installer_AutoPlay_Media_Studio.1]]
; src=DIE installer_AutoPlay_Media_Studio.1 (installer)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 EC ?? 53 56 57 89 65 ?? FF 15 ?? ?? ?? ?? 33 D2 8A D4 89 15 ?? ?? ?? ?? 8B C8
ep_only = true
; format = pe

[DIE Autodesk Self-Extract [installer_Autodesk_Self-Extract.1]]
; src=DIE installer_Autodesk_Self-Extract.1 (installer)
signature = E8 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B C7 74 ?? 85 C6 74 ?? F7 D0
ep_only = true
; format = pe

[DIE AverCryptor [cryptor_AverCryptor.2]]
; src=DIE cryptor_AverCryptor.2 (cryptor)
signature = 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? 8B BD ?? ?? ?? ?? 8B 8D ?? ?? ?? ?? B8
ep_only = true
; format = pe

[DIE BankShield [cryptor_BankShield.2]]
; src=DIE cryptor_BankShield.2 (cryptor)
signature = 48 83 EC 28 48 8D 0D C5 15 00 00 E8 40 0F 00 00 45 31 C0 31 D2 31 C9 E8 54 0F 00 00 45 31 C0
ep_only = true
; format = pe

[DIE BasicCrypt [cryptor_BasicCrypt1.1]]
; src=DIE cryptor_BasicCrypt1.1 (cryptor)
signature = 68 B0 11 40 00 E8 8B FB FF FF 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 F4 01 00 00 64 1B 40 00 00 00 00 00 30 8C 40 00 40 8C 40 00 98 0B 00 00 00 90 40 00 B4 10 40
ep_only = true
; format = pe

[DIE Bat To Exe [packer_BatToExe.2]]
; src=DIE packer_BatToExe.2 (packer)
signature = 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 83 C4 ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? A3
ep_only = true
; format = pe

[DIE Battleship Crypter [cryptor_BattleshipCrypter.2]]
; src=DIE cryptor_BattleshipCrypter.2 (cryptor)
signature = 68 18 14 40 00 E8 F0 FF FF FF 00 00 00 00 00 00 30 00 00 00 38 00 00 00 00 00 00 00 7A 88 CD 65 9A 43 26 4D 8D F7 47 BE 86 15 23 7F
ep_only = true
; format = pe

[DIE BeRoEXEPacker [packer_BeRoEXEPacker.2]]
; src=DIE packer_BeRoEXEPacker.2 (packer)
signature = 83 7C 24 08 01 0F 85
ep_only = true
; format = pe

[DIE BeRoEXEPacker [packer_BeRoEXEPacker.2]]
; src=DIE packer_BeRoEXEPacker.2 (packer)
signature = 60 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? BE ?? ?? ?? ?? B9
ep_only = true
; format = pe

[DIE BeRoEXEPacker [packer_BeRoEXEPacker.2]]
; src=DIE packer_BeRoEXEPacker.2 (packer)
signature = BA ?? ?? ?? ?? 8D B2 ?? ?? ?? ?? 8B 46 ?? 85 C0 74 51 03 C2 8B 7E ?? 8B 1E 85 DB 75 02 8B DF 03 DA 03 FA 52 57 50 FF 15
ep_only = true
; format = pe

[DIE BeRoEXEPacker [packer_BeRoEXEPacker.2]]
; src=DIE packer_BeRoEXEPacker.2 (packer)
signature = 60 FC B9 ?? ?? ?? ?? BE ?? ?? ?? ?? BF ?? ?? ?? ?? F3 A4
ep_only = true
; format = pe

[DIE BeRoEXEPacker [packer_BeRoEXEPacker.2]]
; src=DIE packer_BeRoEXEPacker.2 (packer)
signature = 60 68 ?? ?? ?? ?? 68 ?? ?? ?? 00 68 ?? ?? ?? ?? E8 ?? 04 00 00 ?? ?? ?? ?? ?? ?? ?? ?? ?? 00
ep_only = true
; format = pe

[DIE BeRoEXEPacker [packer_BeRoEXEPacker.2]]
; src=DIE packer_BeRoEXEPacker.2 (packer)
signature = 60 E8 00 00 00 00 5E 81 C6 ?? ?? 00 00 BF ?? ?? ?? ?? 60 81 EC 08 04 00 00 89 E3 57 FC 31 C0 B4
ep_only = true
; format = pe

[DIE BeRoEXEPacker [packer_BeRoEXEPacker.2]]
; src=DIE packer_BeRoEXEPacker.2 (packer)
signature = 60 C8 94 0C 00 60 FC BE ?? ?? ?? ?? AD 89 45 FC 33 C0 F7 D0 89 45 F8 F7 D0 B4 08 B9 23 03 00 00
ep_only = true
; format = pe

[DIE BeRoEXEPacker [packer_BeRoEXEPacker.2]]
; src=DIE packer_BeRoEXEPacker.2 (packer)
signature = 60 BE ?? ?? ?? ?? BF ?? ?? ?? ?? FC B2 80 33 DB A4 B3 02 E8
ep_only = true
; format = pe

[DIE BeRoEXEPacker [packer_BeRoEXEPacker.2]]
; src=DIE packer_BeRoEXEPacker.2 (packer)
signature = 60 BE ?? ?? ?? ?? BF ?? ?? ?? ?? FC AD 8D 1C 07 B0 80 3B FB 73 3B E8
ep_only = true
; format = pe

[DIE BeRoEXEPacker [packer_BeRoEXEPacker.2]]
; src=DIE packer_BeRoEXEPacker.2 (packer)
signature = 83 7C 24 08 01 0F 85 ?? ?? ?? ?? 60 BE ?? ?? ?? ?? BF ?? ?? ?? ?? FC B2 80 33 DB A4 B3 02 E8
ep_only = true
; format = pe

[DIE BeRoEXEPacker [packer_BeRoEXEPacker.2]]
; src=DIE packer_BeRoEXEPacker.2 (packer)
signature = 83 7C 24 08 01 0F 85 ?? ?? ?? ?? 60 BE ?? ?? ?? ?? BF ?? ?? ?? ?? FC AD 8D 1C 07 B0 80 3B FB 73 3B E8
ep_only = true
; format = pe

[DIE BeRoEXEPacker [packer_BeRoEXEPacker.2]]
; src=DIE packer_BeRoEXEPacker.2 (packer)
signature = 83 7C 24 08 01 0F 85 ?? ?? ?? ?? 60 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? BE ?? ?? ?? ?? B9
ep_only = true
; format = pe

[DIE Berio [protector_Berio.2]]
; src=DIE protector_Berio.2 (protector)
signature = 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 E9 01 12 00
ep_only = true
; format = pe

[DIE BitRock Installer [installer_BitRock_Installer.1]]
; src=DIE installer_BitRock_Installer.1 (installer)
signature = 60 BE ?? ?? ?? ?? 8D BE ?? ?? ?? ?? C7 87 ?? ?? ?? ?? ?? ?? ?? ?? 57 89 E5 8D 9C 24 ?? ?? ?? ?? 31 C0 50 39 DC 75 ?? 46 46 53 68
ep_only = true
; format = pe

[DIE BitRock Installer [installer_BitRock_Installer.1]]
; src=DIE installer_BitRock_Installer.1 (installer)
signature = 83 EC ?? C7 04 24 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8D 74 26 ?? 8D BC 27 ?? ?? ?? ?? A1 ?? ?? ?? ?? FF E0
ep_only = true
; format = pe

[DIE BitShape PE Crypt [protector_BitShape_PE_Crypt.2]]
; src=DIE protector_BitShape_PE_Crypt.2 (protector)
signature = 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? B9 7B 09 00 00 8D BD ?? ?? ?? ?? 8B F7 AC
ep_only = true
; format = pe

[DIE BlindSpot [cryptor_BlindSpot.2]]
; src=DIE cryptor_BlindSpot.2 (cryptor)
signature = 56 53 48 83 EC 78 E8 55 16 00 00 85 C0 0F 85 DD 00 00 00 B9 2B 19 63 C4 E8 D3 04 00 00
ep_only = true
; format = pe

[DIE BlindSpot [protector_BlindSpot.2]]
; src=DIE protector_BlindSpot.2 (protector)
signature = 55 8B EC 81 EC 50 02 00 00 8D 85 B0 FE FF FF 53 56 A3 ?? ?? ?? ?? 57 8D 85 B0 FD FF FF 68 00 01 00 00 33 F6 50 56 FF 15 ?? ?? ?? ?? 56 68 80 00 00 00 6A 03 56 56 8D 85 B0 FD FF FF 68 00 00 00 80 50 FF 15 ?? ?? ?? ?? 56 56 68 00 08 00 00 50 89 45 FC FF 15
ep_only = true
; format = pe

[DIE Blizzard PrePatch [installer_Blizzard_PrePatch.1]]
; src=DIE installer_Blizzard_PrePatch.1 (installer)
signature = E8 E8 A1 ?? ?? ?? ?? 85 C0 75 ?? 53 8B 1D ?? ?? ?? ?? 56 57 BE ?? ?? ?? ?? BF ?? ?? ?? ?? 8D 64 24
ep_only = true
; format = pe

[DIE Box Stub [installer_Box_Stub.1]]
; src=DIE installer_Box_Stub.1 (installer)
signature = E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? BB ?? ?? ?? ?? 3B C7 74 ?? 85 C3 74
ep_only = true
; format = pe

[DIE BoxedApp [packer_BoxedApp.2]]
; src=DIE packer_BoxedApp.2 (packer)
signature = C2 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
ep_only = true
; format = pe

[DIE Burneye [protector_Burneye.2]]
; src=DIE protector_Burneye.2 (protector)
signature = FF 35 ?? ?? ?? ?? 9C 60 8B 0D ?? ?? ?? ?? E9
ep_only = true
; format = elf

[DIE Bytessence Install Maker [installer_Bytessence_Install_Maker.1]]
; src=DIE installer_Bytessence_Install_Maker.1 (installer)
signature = 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 83 C4 ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68
ep_only = true
; format = pe

[DIE Bytessence Install Maker [installer_Bytessence_Install_Maker.1]]
; src=DIE installer_Bytessence_Install_Maker.1 (installer)
signature = 48 83 EC ?? 49 C7 C0 ?? ?? ?? ?? 48 31 D2 48 B9 ?? ?? ?? ?? ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 31 C9 E8 ?? ?? ?? ?? 48 89 05 ?? ?? ?? ?? 4D 31 C0 48 C7 C2 ?? ?? ?? ?? 48 31 C9 E8 ?? ?? ?? ?? 48 89 05 ?? ?? ?? ?? 48 B8
ep_only = true
; format = pe

[DIE CDS SS [protector_CDS_SS.2]]
; src=DIE protector_CDS_SS.2 (protector)
signature = 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? FF 74 24 20 E8 D3 03 00 00 0B C0 0F 84 13 03 00 00 89 85 ?? ?? ?? ?? 66 8C D8 A8 04 74 0C C7 85
ep_only = true
; format = pe

[DIE CExe [packer_CExe.2]]
; src=DIE packer_CExe.2 (packer)
signature = 55 8B EC 81 EC 0C 02 ?? ?? 56 BE ?? ?? ?? ?? 8D 85 F8 FE FF FF 56 50 6A ?? FF 15 ?? ?? ?? ?? 8A 8D F8 FE FF FF 33 D2 84 C9 8D 85 F8 FE FF FF 74 16
ep_only = true
; format = pe

[DIE CICompress [packer_CICompress.2]]
; src=DIE packer_CICompress.2 (packer)
signature = 6A 04 68 00 10 00 00 FF 35 ?? ?? ?? ?? 6A 00 FF 15 ?? ?? ?? ?? A3 ?? ?? ?? ?? 97 BE ?? ?? ?? ?? E8 71 00 00 00 3B 05
ep_only = true
; format = pe

[DIE CNetX [installer_CNetX.1]]
; src=DIE installer_CNetX.1 (installer)
signature = 83 EC ?? 56 FF 15 ?? ?? ?? ?? 8B F0 8A 06 3C ?? 75 ?? 8A 46 ?? 46 84 C0 74 ?? 3C ?? 75
ep_only = true
; format = pe

[DIE CZ installer [installer_CZ_installer.1]]
; src=DIE installer_CZ_installer.1 (installer)
signature = 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? E8 53 8B D8 33 C0 A3 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? A1 ?? ?? ?? ?? A3
ep_only = true
; format = pe

[DIE Celesty File Binder [joiner_Celesty_File_Binder.1]]
; src=DIE joiner_Celesty_File_Binder.1 (joiner)
signature = E8 26 1F 00 00 E9 89 FE FF FF 8B FF 55 8B EC 83 EC 20 8B 45 08 56 57 6A 08 59 BE 0C 92 40 00 8D 7D E0 F3 A5 89 45 F8 8B 45 0C 5F 89 45 FC 5E 85 C0 74
ep_only = true
; format = pe

[DIE Celesty File Binder [joiner_Celesty_File_Binder.1]]
; src=DIE joiner_Celesty_File_Binder.1 (joiner)
signature = E8 96 04 00 00 E9 63 FD FF FF 8B FF 55 8B EC 81 EC 28 03 00 00 A3 E8 51 40 00 89 0D E4 51 40 00 89 15 E0 51 40 00 89 1D DC 51 40 00 89 35 D8 51 40 00 89 3D D4 51 40 00 66 8C 15 00
ep_only = true
; format = pe

[DIE Chaos Software installer [installer_Chaos_Software_installer.1]]
; src=DIE installer_Chaos_Software_installer.1 (installer)
signature = 48 83 EC ?? E8 48 89 5C 24 ?? 57 48 83 EC ?? 48 8B ?? ?? ?? ?? ?? 48 83 64 24 ?? ?? 48 BF ?? ?? ?? ?? ?? ?? ?? ?? 48 3B C7 74
ep_only = true
; format = pe

[DIE CipherWall [sfx_CipherWall.1]]
; src=DIE sfx_CipherWall.1 (sfx)
signature = 90 61 BE ?? ?? ?? ?? 8D BE 00 00 FE FF C7 87 C0 20 02 00
ep_only = true
; format = pe

[DIE CliSecure [protector_CliSecure.2]]
; src=DIE protector_CliSecure.2 (protector)
signature = E9 55 8B EC 81 EC 4C 02 00 00 A1 ?? ?? ?? ?? 33 C5 89 45 F4 83
ep_only = true
; format = pe

[DIE Code Virtualizer [protector_Code_Virtualizer.2]]
; src=DIE protector_Code_Virtualizer.2 (protector)
signature = 60 9C FC E8 00 00 00 00 5F 81 EF ?? ?? ?? ?? 8B C7 81 C7 ?? ?? ?? ?? 3B 47 2C 75 02 EB 2E 89 47 2C B9 A7 00 00 00 EB 05 01 44 8F
ep_only = true
; format = pe

[DIE CodeCrypt [protector_CodeCrypt.2]]
; src=DIE protector_CodeCrypt.2 (protector)
signature = E9 ?? ?? ?? ?? EB 02 83 3D 58 EB 02 FF 1D 5B EB 02 0F C7 5F
ep_only = true
; format = pe

[DIE CodeCrypt [protector_CodeCrypt.2]]
; src=DIE protector_CodeCrypt.2 (protector)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? EB 03 FF 1D 34
ep_only = true
; format = pe

[DIE CodeCrypter [cryptor_CodeCrypter.2]]
; src=DIE cryptor_CodeCrypter.2 (cryptor)
signature = 50 58 53 5B 90 BB ?? ?? ?? ?? FF E3 90 CC CC CC 55 8B EC 5D C3
ep_only = true
; format = pe

[DIE CodeFusion Wizard [tool_CodeFusion_Wizard.6]]
; src=DIE tool_CodeFusion_Wizard.6 (tool)
signature = 55 8B EC 83 C4 ?? 53 56 57 E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 83 3D
ep_only = true
; format = pe

[DIE CodeVeil [protector_CodeVeil.2]]
; src=DIE protector_CodeVeil.2 (protector)
signature = E9 E9 8B FF 60 E8 5E E8
ep_only = true
; format = pe

[DIE Codegear Installer [installer_Codegear_Installer.1]]
; src=DIE installer_Codegear_Installer.1 (installer)
signature = 60 BE ?? ?? ?? ?? 8D BE ?? ?? ?? ?? 57 83 CD ?? EB 8B 1E 83 EE ?? 11 DB 72 ?? B8 ?? ?? ?? ?? 01 DB 75 ?? 8B 1E
ep_only = true
; format = pe

[DIE CoffeeCup [sfx_CoffeeCup_SFX.2]]
; src=DIE sfx_CoffeeCup_SFX.2 (sfx)
signature = 55 8B EC 83 C4 ?? 33 C0 89 45 ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 6A ?? 68 ?? ?? ?? ?? 6A
ep_only = true
; format = pe

[DIE CreateInstall [installer_CreateInstall.1]]
; src=DIE installer_CreateInstall.1 (installer)
signature = 55 8B EC 81 EC 20 02 00 00 53 56 57 6A 00 FF 15 ?? ?? ?? ?? 68 ?? ?? ?? ?? 89 45 08 FF 15 ?? ?? ?? ?? 85 C0 74 27 6A 00 A1 ?? ?? ?? ?? 50 FF 15
ep_only = true
; format = pe

[DIE CreateInstall [installer_CreateInstall.1]]
; src=DIE installer_CreateInstall.1 (installer)
signature = 81 EC 0C 04 00 00 53 56 57 55 68 60 50 40 00 6A 01 6A 00 FF 15 ?? ?? ?? ?? 8B F0 FF 15 ?? ?? ?? ?? 3D B7 00 00 00 75 0F 56 FF 15
ep_only = true
; format = pe

[DIE CreateInstall [installer_CreateInstall.1]]
; src=DIE installer_CreateInstall.1 (installer)
signature = 64 A1 ?? ?? ?? ?? 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 EC ?? 53 56 57 89 65 ?? FF 15
ep_only = true
; format = pe

[DIE CreateInstall [installer_CreateInstall.1]]
; src=DIE installer_CreateInstall.1 (installer)
signature = 68 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 0B C0 74 ?? E8
ep_only = true
; format = pe

[DIE Crinkler [protector_Crinkler.2]]
; src=DIE protector_Crinkler.2 (protector)
signature = B8 ?? ?? ?? ?? 31 DB 43 EB 58
ep_only = true
; format = pe

[DIE Crunch [protector_Crunch.2]]
; src=DIE protector_Crunch.2 (protector)
signature = 55 E8 00 00 00 00 5D 83 ED 06 8B C5 55 60
ep_only = true
; format = pe

[DIE CrypKey [installer_CrypKey_Installer.1]]
; src=DIE installer_CrypKey_Installer.1 (installer)
signature = E8 56 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B F0 68 ?? ?? ?? ?? 56 E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 68 ?? ?? ?? ?? 56 E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 68 ?? ?? ?? ?? 56 E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 68 ?? ?? ?? ?? 56 E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 68 ?? ?? ?? ?? 56 E8
ep_only = true
; format = pe

[DIE CrypKey [protector_CrypKey.2]]
; src=DIE protector_CrypKey.2 (protector)
signature = 8B 1D ?? ?? ?? ?? 83 FB 00 75 0A E8 3C 00 00 00 E8 ?? 0A 00 00 8B 44 24 08 50 E8 ?? 02 00 00 A1
ep_only = true
; format = pe

[DIE CrypKey [protector_CrypKey.2]]
; src=DIE protector_CrypKey.2 (protector)
signature = 8B 44 24 ?? 50 E8 55 8B EC 81 C4 ?? ?? ?? ?? 50 81 C4 ?? ?? ?? ?? 53 C7 45
ep_only = true
; format = pe

[DIE Cryptect [protector_Cryptect.2]]
; src=DIE protector_Cryptect.2 (protector)
signature = 68 ?? ?? ?? ?? E8 50 52 E9 53 66 0F CB 56 0F B7 DF 9C 0F BF F3 81 D6 ?? ?? ?? ?? D2 E7 55 8B DA 57
ep_only = true
; format = pe

[DIE Cryptect [protector_Cryptect.2]]
; src=DIE protector_Cryptect.2 (protector)
signature = 68 ?? ?? ?? ?? E8 52 51 66 99 0F CA 99 9C F5 50 C0 DE ?? D2 D4 0F B7 C3 55 0F AB E5 F8 56 57 66
ep_only = true
; format = pe

[DIE Cryptic [cryptor_Cryptic.2]]
; src=DIE cryptor_Cryptic.2 (protector)
signature = B8 ?? ?? ?? ?? BB ?? ?? ?? ?? B9 00 10 00 00 BA ?? ?? ?? ?? 03 D8 03 C8 03 D1 3B CA 74 06 80 31 ?? 41 EB F6 FF E3
ep_only = true
; format = pe

[DIE DBPE [protector_DBPE.2]]
; src=DIE protector_DBPE.2 (protector)
signature = 9C 6A 10 73 0B EB 02 C1 51 E8 06 ?? ?? ?? C4 11 73 F7 5B CD 83 C4 04 EB 02 99 EB FF 0C 24 71 01 E8 79 E0 7A 01 75 83 C4 04 9D EB 01 75 68
ep_only = true
; format = pe

[DIE DBPE [protector_DBPE.2]]
; src=DIE protector_DBPE.2 (protector)
signature = EB 9C 55 57 56 52 51 53 9C E8 ?? ?? ?? ?? 5D 81 ED
ep_only = true
; format = pe

[DIE DBPE [protector_DBPE.2]]
; src=DIE protector_DBPE.2 (protector)
signature = EB 9C 55 57 56 52 51 53 9C E8 5D 81 ED
ep_only = true
; format = pe

[DIE DCrypt Private.2.sg [DCrypt Private.2]]
; src=DIE DCrypt Private.2 ()
signature = B9 ?? ?? ?? ?? E8 00 00 00 00 58 68 ?? ?? ?? ?? 83 E8 0B 0F 18 00 D0 00 48 E2 FB C3
ep_only = true
; format = pe

[DIE DEF [protector_DEF.2]]
; src=DIE protector_DEF.2 (protector)
signature = BE ?? ?? ?? ?? 6A ?? 59 80 7E 07 00 74 11 8B 46 0C 05 ?? ?? ?? ?? 8B 56 10 30 10 40 4A 75 FA 83 C6 28 E2 E4
ep_only = true
; format = pe

[DIE DJoin.1.sg [DJoin.1]]
; src=DIE DJoin.1 ()
signature = C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 ?? ?? ?? ?? ?? ?? ?? ?? 00 ?? ?? ?? ?? 00 ?? ?? ?? ?? ?? 00
ep_only = true
; format = pe

[DIE DJoin.1.sg [DJoin.1]]
; src=DIE DJoin.1 ()
signature = C6 05 ?? ?? ?? ?? 00 ?? ?? ?? ?? ?? ?? ?? ?? 00 ?? ?? ?? ?? 00 ?? ?? ?? ?? ?? 00
ep_only = true
; format = pe

[DIE DNGuard [protector_DNGuard.2]]
; src=DIE protector_DNGuard.2 (protector)
signature = 48 83 EC 28 E8 07 AD
ep_only = true
; format = pe

[DIE DZA Patcher [protector_DZA_Patcher.2]]
; src=DIE protector_DZA_Patcher.2 (protector)
signature = EB 08 35 48 34 30 4C 31 4E 00 60 E8 00 00 00 00 5D 8B D5 81 ED ?? ?? ?? ?? 2B 95 ?? ?? ?? ?? 83 EA 10 89 95 ?? ?? ?? ?? 8B 44 24 20 25 00 00 FF FF
ep_only = true
; format = pe

[DIE DZA Patcher [protector_DZA_Patcher.2]]
; src=DIE protector_DZA_Patcher.2 (protector)
signature = BF ?? ?? ?? ?? 99 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 52 52 52 52 52 52 52 57 E8 15 01 00 00 85 C0 75 1C 99 52 52 57 52 E8 CB 00 00 00 FF 35
ep_only = true
; format = pe

[DIE Daemon Protect [protector_Daemon_Protect.2]]
; src=DIE protector_Daemon_Protect.2 (protector)
signature = 60 60 9C 8C C9 32 C9 E3 9D 61 30 E2 30 E2 31 C0 55 E8
ep_only = true
; format = pe

[DIE DalKrypt [protector_DalKrypt.2]]
; src=DIE protector_DalKrypt.2 (protector)
signature = 68 ?? ?? ?? ?? 58 68 ?? ?? ?? ?? 5F 33 DB EB 0D 8A 14 03 80 EA 07 80 F2 04 88 14 03 43 81 FB ?? ?? ?? ?? 72 EB FF E7
ep_only = true
; format = pe

[DIE Denuvo [protection_Denuvo.5]]
; src=DIE protection_Denuvo.5 (protection)
signature = 51 52 41 50 41 51 4C 8D ?? ?? ?? ?? ?? 4C 8D ?? ?? ?? ?? ?? 4D 29 C1
ep_only = true
; format = pe

[DIE Denuvo [protection_Denuvo.5]]
; src=DIE protection_Denuvo.5 (protection)
signature = 48 8D 0D ?? ?? ?? ?? E9
ep_only = true
; format = pe

[DIE Denuvo [protection_Denuvo.5]]
; src=DIE protection_Denuvo.5 (protection)
signature = 48 89 ?? ?? ?? ?? ?? 48 89 ?? ?? ?? ?? ?? 4C 89 ?? ?? ?? ?? ?? 4C 89 ?? ?? ?? ?? ?? 48 83 FA 01
ep_only = true
; format = pe

[DIE Denuvo [protection_Denuvo.5]]
; src=DIE protection_Denuvo.5 (protection)
signature = ?? ?? ?? ?? ?? ?? ?? ?? 4C 89 1C 24 49 89 E3
ep_only = true
; format = pe

[DIE Denuvo [protection_Denuvo.5]]
; src=DIE protection_Denuvo.5 (protection)
signature = 48 8D 64 24 ?? 50 51 52 80 3D ?? ?? ?? ?? ?? 75 ?? 48 8D 05 ?? ?? ?? ?? 48 8D 0D
ep_only = true
; format = pe

[DIE Denuvo [protection_Denuvo.5]]
; src=DIE protection_Denuvo.5 (protection)
signature = 48 8D A4 24 ?? ?? ?? ?? 50 51 52 80 3D ?? ?? ?? ?? ?? 75 ?? 48 8D 05 ?? ?? ?? ?? 48 8D 0D
ep_only = true
; format = pe

[DIE Denuvo [protection_Denuvo.5]]
; src=DIE protection_Denuvo.5 (protection)
signature = 4D 8D ?? ?? ?? ?? ?? ?? ?? ?? ?? 48 89 ?? ?? ?? ?? ?? 48 8D ?? ?? 48 89 ?? 48 89 ?? 48 89
ep_only = true
; format = pe

[DIE Denuvo [protection_Denuvo.5]]
; src=DIE protection_Denuvo.5 (protection)
signature = 47 61 6D 65 41 73 73 65 6D 62 6C 79 44 65 6E 75 76 6F 44 72 6D 2E 64 6C 6C
ep_only = true
; format = pe

[DIE Denuvo [protection_Denuvo.5]]
; src=DIE protection_Denuvo.5 (protection)
signature = 48 83 EC ?? 48 8D 0D ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 83 F8 00 74 ?? 48 83 C4 58 48 89 25 ?? ?? ?? ?? E9 ?? ?? ?? ?? 48 31 C9
ep_only = true
; format = pe

[DIE Denuvo [protection_Denuvo.5]]
; src=DIE protection_Denuvo.5 (protection)
signature = 48 83 EC 28 48 8D 0D ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 83 F8 00 74 ?? 48 83 C4 28 48 89 25 ?? ?? ?? ?? E9 ?? ?? ?? ?? 48 31 C9
ep_only = true
; format = pe

[DIE Denuvo [protection_Denuvo.5]]
; src=DIE protection_Denuvo.5 (protection)
signature = 55 89 E5 8D ?? ?? ?? ?? ?? ?? E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE Denuvo [protection_Denuvo.5]]
; src=DIE protection_Denuvo.5 (protection)
signature = 8D ?? ?? ?? ?? ?? ?? 89 7C 24 04 89 E7
ep_only = true
; format = pe

[DIE Denuvo protector.2.sg [Denuvo protector.2]]
; src=DIE Denuvo protector.2 ()
signature = 48 8D 0D ?? ?? ?? ?? E9 ?? ?? FF FF 00 00 00 00 00 00
ep_only = true
; format = pe

[DIE DeployMaster [installer_DeployMaster.1]]
; src=DIE installer_DeployMaster.1 (installer)
signature = 55 8B EC 81 C4 ?? ?? ?? ?? 53 33 C0 89 85 ?? ?? ?? ?? 89 85 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30
ep_only = true
; format = pe

[DIE DesktopX Installer [installer_DesktopX_Installer.1]]
; src=DIE installer_DesktopX_Installer.1 (installer)
signature = 6A ?? 68 ?? ?? ?? ?? 6A ?? 6A ?? FF 15 ?? ?? ?? ?? 50 E8 ?? ?? ?? ?? 50 FF 15
ep_only = true
; format = pe

[DIE Digital Mars C/C++ [compiler_DMC.6]]
; src=DIE compiler_DMC.6 (compiler)
signature = 55 8B EC 64 8B 15 ?? ?? ?? ?? 6A FF 68
ep_only = true
; format = pe

[DIE DirTy CrYpt0r [protector_DirTy_CrYpt0r.2]]
; src=DIE protector_DirTy_CrYpt0r.2 (protector)
signature = B8 ?? ?? ?? ?? 32 DB FE C3 30 18 40 3D ?? ?? ?? ?? 7E ?? 68 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE DotFix NiceProtect [protector_DotFix_Nice_Protect.2]]
; src=DIE protector_DotFix_Nice_Protect.2 (protector)
signature = 60 E8 55 00 00 00 8D BD ?? ?? ?? ?? 68 ?? ?? ?? ?? 03 3C 24 8B F7 90 68 ?? ?? ?? ?? 9B DB E3 55 DB 04 24 8B C7 DB 44 24 04 DE C1 DB 1C 24 8B 1C 24 66 AD 51 DB 04 24 90 90 DA 8D ?? ?? ?? ?? DB 1C 24 D1 E1 29
ep_only = true
; format = pe

[DIE DotFix NiceProtect [protector_DotFix_Nice_Protect.2]]
; src=DIE protector_DotFix_Nice_Protect.2 (protector)
signature = 60 BE ?? ?? ?? ?? 8D BE ?? ?? ?? ?? 57 83 CD ?? EB 61 90 90 50 51 74 ?? 83 C8 ?? EB
ep_only = true
; format = pe

[DIE DotFix NiceProtect [protector_DotFix_Nice_Protect.2]]
; src=DIE protector_DotFix_Nice_Protect.2 (protector)
signature = E8 EB 5A EB 52 4A EB EB B9 ?? ?? ?? ?? EB EB DD ?? EB 80 34 11 ?? EB EB E2
ep_only = true
; format = pe

[DIE DragonArmor [protector_DragonArmor.2]]
; src=DIE protector_DragonArmor.2 (protector)
signature = BF ?? ?? ?? ?? 83 C9 FF 33 C0 68 ?? ?? ?? ?? F2 AE F7 D1 49 51 68 ?? ?? ?? ?? E8 11 0A 00 00 83 C4 0C 68
ep_only = true
; format = pe

[DIE DxPack [packer_DxPack.2]]
; src=DIE packer_DxPack.2 (packer)
signature = EB 03 C2 0C 00 55 8B EC 81 EC 00 10 00 00 B8 00 00 ?? ?? B9 00 10 00 00 BA 00 00 ?? ?? 89
ep_only = true
; format = pe

[DIE ELFCrypt [protector_ELFCrypt.2]]
; src=DIE protector_ELFCrypt.2 (protector)
signature = EB 02 06 C6 60 9C BE
ep_only = true
; format = elf

[DIE EP [protector_EP.2]]
; src=DIE protector_EP.2 (protector)
signature = 50 83 C0 17 8B F0 97 33 C0 33 C9 B1 24 AC 86 C4 AC AA 86 C4 AA E2 F6 00 B8 40 00 03 00 3C 40 D2 33 8B 66 14 50 70 8B 8D 34 02 44 8B 18 10 48 70 03 BA
ep_only = true
; format = pe

[DIE EP:Microsoft C/C++ [compiler_EP.MSC.4]]
; src=DIE compiler_EP.MSC.4 (compiler)
signature = 64 A1 00 00 00 00 55 8B EC 6A FF 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 50 64 89 25 00 00 00 00 83 EC ?? 53 56 57 89 65
ep_only = true
; format = pe

[DIE EP:Microsoft C/C++ [compiler_EP.MSC.4]]
; src=DIE compiler_EP.MSC.4 (compiler)
signature = 64 A1 00 00 00 00 55 8B EC 6A FF 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 50 8B 45 ?? 64 89 25 00 00 00 00 83 EC ?? 85 C0 53 56 57 89 65
ep_only = true
; format = pe

[DIE EP:Microsoft C/C++ [compiler_EP.MSC.4]]
; src=DIE compiler_EP.MSC.4 (compiler)
signature = 53 56 57 BB ?? ?? ?? ?? 8B 7C ?? ?? 55 3B FB 75 ?? 01 1D
ep_only = true
; format = pe

[DIE EP:Microsoft C/C++ [compiler_EP.MSC.4]]
; src=DIE compiler_EP.MSC.4 (compiler)
signature = 53 B8 ?? ?? ?? ?? 8B 5C ?? ?? 56 57 85 DB 55 75 ?? 83 3D ?? ?? ?? ?? ?? 75 ?? 33 C0
ep_only = true
; format = pe

[DIE EXE Password Protector [protector_EXE_Password_Protector.2]]
; src=DIE protector_EXE_Password_Protector.2 (protector)
signature = 6A 60 68 10 B5 40 00 E8 2E 02 00 00 BF 94 00 00 00 8B C7 E8 22 F4 FF FF 89 65 E8 8B F4 89 3E 56 FF 15 10 B0 40 00 8B 4E 10 89 0D 00 ED 40 00 8B 46 04
ep_only = true
; format = pe

[DIE EXECrypt [protector_EXECrypt.2]]
; src=DIE protector_EXECrypt.2 (protector)
signature = 90 90 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? B9 15 00 00 00 83 C1 04 83 C1 01 EB 05 EB FE 83 C7 56 EB 00 EB 00
ep_only = true
; format = pe

[DIE EXEpress [installer_EXEpress.1]]
; src=DIE installer_EXEpress.1 (installer)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 EC ?? 53 56 57 89 65
ep_only = true
; format = pe

[DIE Elan License Manager [protector_Elan_License_Manager.1]]
; src=DIE protector_Elan_License_Manager.1 (protector)
signature = 8B 44 24 ?? 83 F8 ?? 0F 85 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 8B 0D ?? ?? ?? ?? A3 ?? ?? ?? ?? 85 C9 75 ?? 3C ?? 75 ?? A9
ep_only = true
; format = pe

[DIE ElecKey [protector_ElecKey.2]]
; src=DIE protector_ElecKey.2 (protector)
signature = 41 50 41 51 51 52 57 53 55 56 E8 00 00 00 00 5B 48 B8 ?? ?? ?? ?? ?? ?? ?? ?? 48 2B D8 48 8B EB
ep_only = true
; format = pe

[DIE ElecKey [protector_ElecKey.2]]
; src=DIE protector_ElecKey.2 (protector)
signature = 51 52 57 53 55 56 E8 00 00 00 00 5B B8 ?? ?? ?? ?? 2B D8
ep_only = true
; format = pe

[DIE EncryptPE [protector_EncryptPE.2]]
; src=DIE protector_EncryptPE.2 (protector)
signature = 80 7C 24 ?? ?? 0F 85 ?? ?? ?? ?? 60 BE ?? ?? ?? ?? 8D BE ?? ?? ?? ?? 57 83 CD ?? EB
ep_only = true
; format = pe

[DIE Enigma [installer_Enigma_Installer.1]]
; src=DIE installer_Enigma_Installer.1 (installer)
signature = E8 ?? ?? 01 00 E9
ep_only = true
; format = pe

[DIE Enigma [protector_ENIGMA.2]]
; src=DIE protector_ENIGMA.2 (protector)
signature = 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 9A ?? ?? ?? ?? ?? ?? E9 60 E8 00 00 00 00 5D ?? ED
ep_only = true
; format = pe

[DIE Enigma [protector_ENIGMA.2]]
; src=DIE protector_ENIGMA.2 (protector)
signature = 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? 81 ED ?? ?? ?? ?? E9
ep_only = true
; format = pe

[DIE Enigma [protector_ENIGMA.2]]
; src=DIE protector_ENIGMA.2 (protector)
signature = 68 ?? ?? ?? ?? E8 EB 83 C4 ?? E9 60 E8 00 00 00 00 5D 81 ED
ep_only = true
; format = pe

[DIE Enigma [protector_ENIGMA.2]]
; src=DIE protector_ENIGMA.2 (protector)
signature = EB E9 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? 81 ED ?? ?? ?? ?? E9
ep_only = true
; format = pe

[DIE Enigma [protector_ENIGMA.2]]
; src=DIE protector_ENIGMA.2 (protector)
signature = E8 83 C4 ?? E9 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? 81 ED ?? ?? ?? ?? E9
ep_only = true
; format = pe

[DIE Enigma [protector_ENIGMA.2]]
; src=DIE protector_ENIGMA.2 (protector)
signature = 60 E8 00 00 00 00 5D 83 ?? ?? 81 ED
ep_only = true
; format = pe

[DIE Enigma [protector_ENIGMA.2]]
; src=DIE protector_ENIGMA.2 (protector)
signature = EB E9 60 E8 00 00 00 00 5D 83 ?? ?? 81 ED
ep_only = true
; format = pe

[DIE Enigma [protector_ENIGMA.2]]
; src=DIE protector_ENIGMA.2 (protector)
signature = 50 51 52 53 55 56 57 41 50 41 51 41 52 41 53 41 54 41 55 41 56 41 57 48 9C 48 81 EC 08 00 00 00 0F AE 1C 24 E8 00 00 00 00 5D
ep_only = true
; format = pe

[DIE Enigma [protector_ENIGMA.2]]
; src=DIE protector_ENIGMA.2 (protector)
signature = EB 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? 81 ED ?? ?? ?? ?? E9
ep_only = true
; format = pe

[DIE Enigma [protector_ENIGMA.2]]
; src=DIE protector_ENIGMA.2 (protector)
signature = 60 64 8B 2D ?? ?? ?? ?? 3E 8B 6D ?? 3E 8B 6D ?? E8 ?? ?? ?? ?? BB ?? ?? ?? ?? C3
ep_only = true
; format = pe

[DIE Eronana [packer_SimplePackerByEronana.2]]
; src=DIE packer_SimplePackerByEronana.2 (packer)
signature = 60 68 00 ?? ?? ?? E8 17 FC FF FF 89 45 FC 61 FF 65 FC 00 00 00 00 00 00 00 00 00
ep_only = true
; format = pe

[DIE Escargot [protector_Escargot.2]]
; src=DIE protector_Escargot.2 (protector)
signature = EB 08 28 65 73 63 30 2E 31 29 60 68
ep_only = true
; format = pe

[DIE Escargot [protector_Escargot.2]]
; src=DIE protector_Escargot.2 (protector)
signature = EB 04 40 30 2E 31 60 68
ep_only = true
; format = pe

[DIE Eschalon Installer [installer_Eschalon_installer.1]]
; src=DIE installer_Eschalon_installer.1 (installer)
signature = 55 8B EC 81 C4 ?? ?? ?? ?? 53 56 57 33 C0 89 85 ?? ?? ?? ?? 89 85 ?? ?? ?? ?? E8 E8 31 D2 8D
ep_only = true
; format = pe

[DIE ExE Pack [packer_ExE_Pack.2]]
; src=DIE packer_ExE_Pack.2 (packer)
signature = 90 90 90 90 61 B8 ?? ?? ?? ?? FF E0 55 8B EC 60 55 8B 75 08 8B 7D 0C E8 02 00 00 00 EB 04 8B 1C 24 C3 81 C3
ep_only = true
; format = pe

[DIE ExE Pack [packer_ExE_Pack.2]]
; src=DIE packer_ExE_Pack.2 (packer)
signature = EB 01 90 90 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE Excalibur [protector_Excalibur.2]]
; src=DIE protector_Excalibur.2 (protector)
signature = E9 60 E8 58 61 EB 60 9C 9C 6A ?? 73 ?? EB
ep_only = true
; format = pe

[DIE Excelsior Installer [installer_Excelsior_Installer.1]]
; src=DIE installer_Excelsior_Installer.1 (installer)
signature = 83 EC ?? 53 55 56 57 E8 ?? ?? ?? ?? 6A ?? 5B 39 1D ?? ?? ?? ?? 8B F3 7E ?? 8B 3D ?? ?? ?? ?? A1 ?? ?? ?? ?? 8B ?? ?? 8A 08
ep_only = true
; format = pe

[DIE Exe Guarder [protector_Exe_Guarder.2]]
; src=DIE protector_Exe_Guarder.2 (protector)
signature = 55 8B EC 83 C4 D0 53 56 57 8D 75 FC 8B 44 24 30 25 00 00 FF FF 81 38 4D 5A 90 00 74 07 2D 00 10 00 00 EB F1 89 45 FC E8 C8 FF FF FF 2D B2 04 00 00
ep_only = true
; format = pe

[DIE Exe Shield [protector_Exe_Shield.2]]
; src=DIE protector_Exe_Shield.2 (protector)
signature = EB 06 68 ?? ?? 06 00 C3 9C 60 E8 02 00 00
ep_only = true
; format = pe

[DIE Exe Shield [protector_Exe_Shield.2]]
; src=DIE protector_Exe_Shield.2 (protector)
signature = 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? B9 EB 08 00 00 8D BD ?? ?? ?? ?? 8B F7 AC ?? ?? ?? F8
ep_only = true
; format = pe

[DIE Exe Shield [protector_Exe_Shield.2]]
; src=DIE protector_Exe_Shield.2 (protector)
signature = 55 8B EC 53 56 57 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? B9 ?? ?? ?? ?? 81 E9 ?? ?? ?? ?? 8B D5 81 C2
ep_only = true
; format = pe

[DIE Exe32Pack [packer_EXE32Pack.2]]
; src=DIE packer_EXE32Pack.2 (packer)
signature = 3B C0 74 02 81 83 55 3B C0 74 02 81 83 53 3B C9 74 01 BC 56 3B D2 74 02 81 85 57 E8 00 00 00 00 3B DB 74 01 BE 5D 8B D5 81 ED
ep_only = true
; format = pe

[DIE ExeFog [protector_EXEFog.2]]
; src=DIE protector_EXEFog.2 (protector)
signature = 56 E8 5E 5E E9 E8 5D 83 C5 ?? 55 C3
ep_only = true
; format = pe

[DIE ExeFog [protector_EXEFog.2]]
; src=DIE protector_EXEFog.2 (protector)
signature = 52 E8 83 C4 ?? 5A 8B E4 51 0F B6 C9 81 E5
ep_only = true
; format = pe

[DIE ExeJoiner [joiner_ExeJoiner.1]]
; src=DIE joiner_ExeJoiner.1 (joiner)
signature = 68 ?? ?? ?? ?? 68 04 01 00 00 E8 39 03 00 00 05 ?? ?? ?? ?? C6 00 5C 68 04 01 00 00 68
ep_only = true
; format = pe

[DIE ExePacker [packer_ExePacker.2]]
; src=DIE packer_ExePacker.2 (packer)
signature = 48 83 EC 28 E8 4B 02 00 00 48 83 C4 28 E9 7A FE FF FF CC CC 48 83 EC 28 E8 0F 00 00 00
ep_only = true
; format = pe

[DIE ExeSmasher [protector_ExeSmasher.2]]
; src=DIE protector_ExeSmasher.2 (protector)
signature = 9C FE 03 ?? 60 BE ?? ?? ?? ?? 8D BE ?? 10 FF FF 57 83 CD FF EB 10
ep_only = true
; format = pe

[DIE ExeSplitter [joiner_ExeSplitter.1]]
; src=DIE joiner_ExeSplitter.1 (joiner)
signature = E9 95 02 00 00 64 A1 00 00 00 00 83 38 FF 74 04 8B 00 EB F7 8B 40 04 C3 55 8B EC B8 00 00 00 00 8B 75 08 81 E6 00 00 FF FF
ep_only = true
; format = pe

[DIE ExeSplitter [joiner_ExeSplitter.1]]
; src=DIE joiner_ExeSplitter.1 (joiner)
signature = E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? E8 66 FE FF FF 55 50 8D 9D ?? ?? ?? ?? 53 8D 9D
ep_only = true
; format = pe

[DIE ExeSplitter [joiner_ExeSplitter.1]]
; src=DIE joiner_ExeSplitter.1 (joiner)
signature = E9 FE 01 00 00 ?? ?? ?? ?? ?? ?? ?? 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 73 76 63 45 72 30 31 31 2E 74 6D 70 00
ep_only = true
; format = pe

[DIE ExeSplitter [joiner_ExeSplitter.1]]
; src=DIE joiner_ExeSplitter.1 (joiner)
signature = E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? B9 ?? ?? ?? ?? 8D 85 ?? ?? ?? ?? 80 30 66 40 E2 FA 8F 98 67 66 66
ep_only = true
; format = pe

[DIE ExeStealth [protector_ExeStealth.2]]
; src=DIE protector_ExeStealth.2 (protector)
signature = 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? B9 7B 09 00 00 8B F7 AC
ep_only = true
; format = pe

[DIE ExeStealth [protector_ExeStealth.2]]
; src=DIE protector_ExeStealth.2 (protector)
signature = EB 00 60 EB 00 E8 00 00 00 00 5D 81 ED
ep_only = true
; format = pe

[DIE ExeStealth [protector_ExeStealth.2]]
; src=DIE protector_ExeStealth.2 (protector)
signature = EB 00 EB 2F 53 68 61 72 65 77 61 72 65 20 2D 20 45 78 65 53 74 65 61 6C 74 68 00
ep_only = true
; format = pe

[DIE ExeStealth [protector_ExeStealth.2]]
; src=DIE protector_ExeStealth.2 (protector)
signature = EB 00 EB 17 53 68 61 72 65 77 61 72 65 20 2D 20 45 78 65 53 74 65 61 6C 74 68 00
ep_only = true
; format = pe

[DIE ExeStealth [protector_ExeStealth.2]]
; src=DIE protector_ExeStealth.2 (protector)
signature = 90 60 90 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? B9 15 00 00 00
ep_only = true
; format = pe

[DIE ExeStealth [protector_ExeStealth.2]]
; src=DIE protector_ExeStealth.2 (protector)
signature = EB 58 53 68 61 72 65 77 61 72 65 2D 56 65 72 73 69 6F 6E 20 45 78 65 53 74 65 61 6C 74 68
ep_only = true
; format = pe

[DIE ExeStealth [protector_ExeStealth.2]]
; src=DIE protector_ExeStealth.2 (protector)
signature = EB 65 45 78 65 53 74 65 61 6C 74 68 20 56 32 20 2D 20 77 77 77
ep_only = true
; format = pe

[DIE FDM Installer [installer_FDM_Installer.1]]
; src=DIE installer_FDM_Installer.1 (installer)
signature = 55 8B EC 6A FF 68 20 71 40 00 68 2C 36 40 00
ep_only = true
; format = pe

[DIE FEITIAN Rockey4nd Software Protection [protector_Rockey4nd_Enveloper.2]]
; src=DIE protector_Rockey4nd_Enveloper.2 (protector)
signature = E8 ?? ?? ?? ?? C3 22 80 BA 30 38 85 7F 8A 43 9B 19 2A FD FB E1 8B CA 23 7B 58 84 7A AA F8 4E BB AC 79 5E E5 56 17 88 FF 15 50 C3
ep_only = true
; format = pe

[DIE FEITIAN Rockey4nd Software Protection [protector_Rockey4nd_Enveloper.2]]
; src=DIE protector_Rockey4nd_Enveloper.2 (protector)
signature = EB 02 90 90 90 E9 ?? ?? ?? ?? C3
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = BE ?? ?? ?? ?? BF ?? ?? ?? ?? BB ?? ?? ?? ?? 53 BB ?? ?? ?? ?? B2 80
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = BB ?? ?? ?? ?? BF ?? ?? ?? ?? BE ?? ?? ?? ?? 53 E8 0A 00 00 00 02 D2 75 05 8A 16 46 12 D2
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = BB ?? ?? ?? ?? BF ?? ?? ?? ?? BE ?? ?? ?? ?? FC B2 80 8A 06 46 88 07 47 02 D2 75 05 8A 16
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = EB 01 02 EB 02 CD 20 B8 ?? ?? ?? ?? EB 01 55 BE F4 00 00 00 13 DF 13 D8 0F B6 38 D1 F3 F7
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = EB 02 CD 20 2B C8 68 ?? ?? ?? ?? EB 02 1E BB 5E EB 02 CD 20 68 B1 2B 6E 37 40 5B 0F B6 C9
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = 23 CA EB 02 5A 0D E8 02 00 00 00 6A 35 58 C1 C9 10 BE ?? ?? ?? ?? 0F B6 C9 EB 02 CD 20 BB
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = EB 01 2E EB 02 A5 55 BB ?? ?? ?? ?? 87 FE 8D 05 AA CE E0 63 EB 01 75 BA 5E CE E0 63 EB 02
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = EB 02 CD 20 EB 02 CD 20 EB 02 CD 20 C1 E6 18 BB ?? ?? ?? ?? EB 02 82 B8 EB 01 10 8D 05 F4
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = 1B DB E8 02 00 00 00 1A 0D 5B 68 ?? ?? ?? ?? E8 01 00 00 00 EA 5A 58 EB 02 CD 20 68 F4 00
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = F7 D8 0F BE C2 BE ?? ?? ?? ?? 0F BE C9 BF 08 3B 65 07 EB 02 D8 29 BB EC C5 9A F8 EB 01 94
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = 03 F7 23 FE 33 FB EB 02 CD 20 BB ?? ?? ?? ?? EB 01 86 EB 01 90 B8 F4 00 00 00 83 EE 05 2B
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = EB 02 09 94 0F B7 FF 68 ?? ?? ?? ?? 81 F6 8E 00 00 00 5B EB 02 11 C2 8D 05 F4 00 00 00 47
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = E8 01 00 00 00 5A 5E E8 02 00 00 00 BA DD 5E 03 F2 EB 01 64 BB ?? ?? ?? ?? 8B FA EB 01 A8
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = 0B D0 8B DA E8 02 00 00 00 40 A0 5A EB 01 9D B8 ?? ?? ?? ?? EB 02 CD 20 03 D3 8D 35 F4 00
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = 03 DE EB 01 F8 B8 ?? ?? ?? ?? EB 02 CD 20 68 17 A0 B3 AB EB 01 E8 59 0F B6 DB 68 0B A1 B3
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = C1 CE 10 C1 F6 0F 68 ?? ?? ?? ?? 2B FA 5B 23 F9 8D 15 ?? ?? ?? ?? E8 01 00 00 00 B6 5E 0B
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = E8 01 00 00 00 0E 59 E8 01 00 00 00 58 58 BE ?? ?? ?? ?? EB 02 61 E9 68 F4 00 00 00 C1 C8
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = EB 01 4D 83 F6 4C 68 ?? ?? ?? ?? EB 02 CD 20 5B EB 01 23 68 48 1C 2B 3A E8 02 00 00 00 38
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = EB 02 AB 35 EB 02 B5 C6 8D 05 ?? ?? ?? ?? C1 C2 11 BE F4 00 00 00 F7 DB F7 DB 0F BE 38 E8
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = C1 F0 07 EB 02 CD 20 BE ?? ?? ?? ?? 1B C6 8D 1D F4 00 00 00 0F B6 06 EB 02 CD 20 8A 16 0F
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = 0F BE C1 EB 01 0E 8D 35 C3 BE B6 22 F7 D1 68 43 ?? ?? 22 EB 02 B5 15 5F C1 F1 15 33 F7 80
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = 0F B6 D0 E8 01 00 00 00 0C 5A B8 ?? ?? ?? ?? EB 02 00 DE 8D 35 F4 00 00 00 F7 D2 EB 02 0E
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = 33 C2 2C FB 8D 3D 7E 45 B4 80 E8 02 00 00 00 8A 45 58 68 02 ?? 8C 7F EB 02 CD 20 5E 80 C9
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = EB 02 CD 20 EB 01 91 8D 35 ?? ?? ?? ?? 33 C2 68 83 93 7E 7D 0C A4 5B 23 C3 68 77 93 7E 7D
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = C1 E0 06 EB 02 CD 20 EB 01 27 EB 01 24 BE ?? ?? ?? ?? 49 EB 01 99 8D 1D F4 00 00 00 EB 01
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = BB ?? ?? ?? ?? BF ?? ?? ?? ?? BE ?? ?? ?? ?? 53 BB ?? ?? ?? ?? B2 80 A4 B6 80 FF D3 73 F9
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = BE ?? ?? ?? ?? AD 93 AD 97 AD 56 96 B2 80 A4 B6 80 FF 13 73
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = BE ?? ?? ?? ?? AD 97 AD 56 96 83 CD ?? EB
ep_only = true
; format = pe

[DIE FSG [packer_FSG.2]]
; src=DIE packer_FSG.2 (packer)
signature = 87 25 ?? ?? ?? ?? 61 94 55 A4 B6 ?? FF 13
ep_only = true
; format = pe

[DIE FakeNinja [protector_FakeNinja.2]]
; src=DIE protector_FakeNinja.2 (protector)
signature = 64 A1 18 00 00 00 EB 02 C3 11 8B 40 30 EB 01 0F 0F B6 40 02 83 F8 01 74 FE EB 01 E8 90 C0 FF FF EB 03 BD F4 B5 64 A1 30 00 00 00 0F
ep_only = true
; format = pe

[DIE FakeNinja [protector_FakeNinja.2]]
; src=DIE protector_FakeNinja.2 (protector)
signature = BA ?? ?? ?? ?? FF E2 ?? ?? ?? ?? FF 35 ?? ?? ?? ?? E8 40
ep_only = true
; format = pe

[DIE FakeNinja.2.sg [FakeNinja.2]]
; src=DIE FakeNinja.2 ()
signature = 64 A1 18 00 00 00 EB 02 C3 11 8B 40 30 EB 01 0F 0F B6 40 02 83 F8 01 74 FE EB 01 E8 90 C0 FF FF EB 03 BD F4 B5 64 A1 30 00 00 00
ep_only = true
; format = pe

[DIE Feokt run-time [packer_Feokt.2]]
; src=DIE packer_Feokt.2 (packer)
signature = 89 25 ?? ?? ?? ?? BF ?? ?? ?? ?? 31 C0 B9 ?? ?? ?? ?? 29 F9 FC F3 AA 9B DB E3 50 66 9B D9 3C 24 9B
ep_only = true
; format = pe

[DIE Fish PE [protector_Fish_PE.2]]
; src=DIE protector_Fish_PE.2 (protector)
signature = 60 E8 07 00 00 00 61 68 ?? ?? ?? ?? C3 5E 56
ep_only = true
; format = pe

[DIE Fish PE [protector_Fish_PE.2]]
; src=DIE protector_Fish_PE.2 (protector)
signature = 60 E8 21 00 00 00 EB 61 68 ?? ?? ?? ?? C3 5E 56
ep_only = true
; format = pe

[DIE Fish PE [protector_Fish_PE.2]]
; src=DIE protector_Fish_PE.2 (protector)
signature = 60 B8 ?? ?? ?? ?? FF D0 5A
ep_only = true
; format = pe

[DIE Fish PE [protector_Fish_PE.2]]
; src=DIE protector_Fish_PE.2 (protector)
signature = 60 E8 ?? ?? ?? ?? 61 68 ?? ?? ?? ?? C3
ep_only = true
; format = pe

[DIE Fish PE [protector_Fish_PE.2]]
; src=DIE protector_Fish_PE.2 (protector)
signature = 60 B8 ?? ?? ?? ?? FF D0
ep_only = true
; format = pe

[DIE FishPE Shield [protector_FishPE_Shield.2]]
; src=DIE protector_FishPE_Shield.2 (protector)
signature = 60 E8 ?? ?? ?? ?? C3 90 09 00 00 00 2C 00 00 00 ?? ?? ?? ?? C4 03 00 00 BC A0 00 00 00 40 01 00
ep_only = true
; format = pe

[DIE FishPE Shield [protector_FishPE_Shield.2]]
; src=DIE protector_FishPE_Shield.2 (protector)
signature = 60 E8 ?? ?? ?? ?? 61 C3
ep_only = true
; format = pe

[DIE FishPE Shield [protector_FishPE_Shield.2]]
; src=DIE protector_FishPE_Shield.2 (protector)
signature = 60 E8 55 8B EC 81 C4 70 FF FF FF 53 56 57
ep_only = true
; format = pe

[DIE FishPE Shield [protector_FishPE_Shield.2]]
; src=DIE protector_FishPE_Shield.2 (protector)
signature = 60 E8 ?? ?? ?? ?? FF D0 C3
ep_only = true
; format = pe

[DIE FixupPak [protector_FixupPak.2]]
; src=DIE protector_FixupPak.2 (protector)
signature = 55 E8 00 00 00 00 5D 81 ED ?? ?? 00 00 BE 00 ?? 00 00 03 F5 BA 00 00 ?? ?? 2B D5 8B DD 33 C0 AC 3C 00 74 3D 3C 01 74 0E
ep_only = true
; format = pe

[DIE Flash Player [library_FlashPlayer.1]]
; src=DIE library_FlashPlayer.1 (library)
signature = 83 ?? ?? 56 FF 15 ?? ?? ?? ?? 8B F0 8A 06 3C ?? 75 ?? 8A ?? ?? 46 3C ?? 74 ?? 84 C0 74 ?? 8A ?? ?? 46 3C ?? 75 ?? 80 ?? ?? 75 ?? 46 EB ?? 3C ?? 7E ?? 8A
ep_only = true
; format = pe

[DIE Flash Player [library_FlashPlayer.1]]
; src=DIE library_FlashPlayer.1 (library)
signature = 83 ?? ?? 56 FF 15 ?? ?? ?? ?? 8B F0 8A 06 3C ?? 75 ?? 8A ?? ?? 46 3C ?? 74 ?? 84 C0 75 ?? 3C ?? 75 ?? 46 EB ?? 3C ?? 76 ?? 8D A4
ep_only = true
; format = pe

[DIE FlashBack [protector_FlashBack_Protector.2]]
; src=DIE protector_FlashBack_Protector.2 (protector)
signature = 60 60 9C 8C C9 32 C9 E3 9D 61 90 60 90 61 EB 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE Fly-Crypter [cryptor_Fly-Crypter.2]]
; src=DIE cryptor_Fly-Crypter.2 (cryptor)
signature = 53 56 57 55 BB 2C ?? ?? 44 BE 00 30 44 44 BF 20 ?? ?? 44 80 7B 28 00 75 16 83 3F 00 74 11 8B 17 89 D0 33 D2 89 17 8B
ep_only = true
; format = pe

[DIE Fly-Crypter [cryptor_Fly-Crypter.2]]
; src=DIE cryptor_Fly-Crypter.2 (cryptor)
signature = 55 8B EC 83 C4 F0 53 B8 18 22 44 44 E8 7F F7 FF FF E8 0A F1 FF FF B8 09 00 00 00 E8 5C F1 FF FF 8B D8 85 DB 75 05
ep_only = true
; format = pe

[DIE Free Basic.4.sg [Free Basic.4]]
; src=DIE Free Basic.4 ()
signature = 55 89 E5 83 EC 08 C7 04 24 ?? 00 00 00 FF 15 ?? ?? ?? ?? E8 ?? FF FF FF 89 EC 31 C0 5D C3 89 F6 55 89 E5 83 EC 08
ep_only = true
; format = pe

[DIE Free Pascal [compiler_Free_Pascal.4]]
; src=DIE compiler_Free_Pascal.4 (compiler)
signature = 59 89 E3 8D 44 ?? ?? 83 E4 ?? 89 15 ?? ?? ?? ?? A3 ?? ?? ?? ?? 89 0D ?? ?? ?? ?? 89 1D ?? ?? ?? ?? E8 ?? ?? ?? ?? 89 25 ?? ?? ?? ?? 31 ED E8 ?? ?? ?? ?? C3
ep_only = true
; format = elf

[DIE Free Pascal [compiler_Free_Pascal.6]]
; src=DIE compiler_Free_Pascal.6 (compiler)
signature = C6 05 ?? ?? ?? ?? 01 E8 ?? ?? 00 00 C6 05 ?? ?? ?? ?? 00 E8 ?? ?? 00 00 50 E8 00 00 00 00 FF 25 ?? ?? ?? ?? 55
ep_only = true
; format = pe

[DIE Free Pascal [compiler_Free_Pascal.6]]
; src=DIE compiler_Free_Pascal.6 (compiler)
signature = C6 05 ?? ?? ?? ?? 00 E8 ?? ?? 00 00 50 E8 00 00 00 00 FF 25 ?? ?? ?? ?? 55 89 E5
ep_only = true
; format = pe

[DIE Free Pascal [compiler_Free_Pascal.6]]
; src=DIE compiler_Free_Pascal.6 (compiler)
signature = 55 89 E5 C6 05 ?? ?? ?? ?? 00 E8 ?? ?? ?? ?? 55 31 ED 89 E0 A3 ?? ?? ?? ?? 66 8C D5 89 2D
ep_only = true
; format = pe

[DIE Free Pascal [compiler_Free_Pascal.6]]
; src=DIE compiler_Free_Pascal.6 (compiler)
signature = C6 05 ?? ?? ?? ?? 00 55 89 E5 53 56 57 8B 7D 08 89 3D ?? ?? ?? ?? 8B 7D 0C 89 3D ?? ?? ?? ?? 8B 7D 10 89 3D
ep_only = true
; format = pe

[DIE Free Pascal [compiler_Free_Pascal.6]]
; src=DIE compiler_Free_Pascal.6 (compiler)
signature = 55 89 E5 C6 05 ?? ?? ?? ?? 00 E8 ?? ?? ?? ?? 6A 00 64 FF 35 00 00 00 00 89 E0 A3
ep_only = true
; format = pe

[DIE Free Pascal [compiler_Free_Pascal.6]]
; src=DIE compiler_Free_Pascal.6 (compiler)
signature = C6 05 ?? ?? ?? ?? 01 E8 74 00 00 00 C6 05 ?? ?? ?? ?? 00 E8 68 00 00 00 50 E8 00 00 00 00 FF 25 ?? ?? ?? ?? 90
ep_only = true
; format = pe

[DIE Free Pascal [compiler_Free_Pascal.6]]
; src=DIE compiler_Free_Pascal.6 (compiler)
signature = 55 89 E5 C6 05 ?? ?? ?? ?? 01 68 ?? ?? ?? ?? 6A F6 E8 ?? ?? ?? ?? 50 E8
ep_only = true
; format = pe

[DIE Free Pascal [compiler_Free_Pascal.6]]
; src=DIE compiler_Free_Pascal.6 (compiler)
signature = C6 05 ?? ?? ?? ?? ?? E8 55 89 E5 C6 05 ?? ?? ?? ?? ?? E8 ?? ?? ?? ?? 55 31 ED 89 E0 A3 ?? ?? ?? ?? 66 8C D5 89 2D ?? ?? ?? ?? DB E3 D9
ep_only = true
; format = pe

[DIE FreeCryptor [cryptor_FreeCryptor.2]]
; src=DIE cryptor_FreeCryptor.2 (cryptor)
signature = 8B 04 24 40 90 83 C0 07 80 38 90 90 74 02 EB FF
ep_only = true
; format = pe

[DIE FreeCryptor [cryptor_FreeCryptor.2]]
; src=DIE cryptor_FreeCryptor.2 (cryptor)
signature = 33 D2 90 1E 68 ?? ?? ?? ?? 0F A0 1F 8B 02 90 50 54 8F 02 90 90 8E 64 24 08 FF E2 58 50 33 D2 52 83 F8 01 9B 40 8A 10 89 14 24
ep_only = true
; format = pe

[DIE FreeCryptor [cryptor_FreeCryptor.2]]
; src=DIE cryptor_FreeCryptor.2 (cryptor)
signature = 90 90 9B 59 1E 90 9B 90 33 D2 9B 68 ?? ?? ?? ?? 9B 9B 0F A0 1F 8B 0A 9B 51 54 8F 02 90 90 9B
ep_only = true
; format = pe

[DIE FreeJoiner [joiner_FreeJoiner.1]]
; src=DIE joiner_FreeJoiner.1 (joiner)
signature = 90 87 FF 90 90 B9 2B 00 00 00 BA ?? ?? ?? ?? 83 C2 03 90 87 FF 90 90 B9 04 00 00 00 90 87 FF 90 33 C9 C7 05
ep_only = true
; format = pe

[DIE FreeJoiner [joiner_FreeJoiner.1]]
; src=DIE joiner_FreeJoiner.1 (joiner)
signature = E8 46 FD FF FF 50 E8 0C 00 00 00 FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25
ep_only = true
; format = pe

[DIE FreeJoiner [joiner_FreeJoiner.1]]
; src=DIE joiner_FreeJoiner.1 (joiner)
signature = E8 33 FD FF FF 50 E8 0D 00 00 00 CC FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25
ep_only = true
; format = pe

[DIE FreeJoiner [joiner_FreeJoiner.1]]
; src=DIE joiner_FreeJoiner.1 (joiner)
signature = 86 D6 90 86 F2 B9 93 60 08 FE 90 86 D6 90 86 F2 B9 9D 13 45 01 86 D6 90 86 F2 81 C2 93 60 08 FE 33 C9 B9 30 74 4D
ep_only = true
; format = pe

[DIE FreeJoiner [joiner_FreeJoiner.1]]
; src=DIE joiner_FreeJoiner.1 (joiner)
signature = 55 8B EC 83 C4 F0 86 FF 68 00 01 00 00 68 ?? ?? ?? ?? 6A 00 E8 F3 01 00 00 8A C0 6A 00 68 80 00 00 00 6A 03 6A 00
ep_only = true
; format = pe

[DIE FreeJoiner [joiner_FreeJoiner.1]]
; src=DIE joiner_FreeJoiner.1 (joiner)
signature = E8 ?? ?? FF FF 6A 00 E8 0D 00 00 00 CC FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25
ep_only = true
; format = pe

[DIE FreeJoiner [joiner_FreeJoiner.1]]
; src=DIE joiner_FreeJoiner.1 (joiner)
signature = 55 8B EC 83 C4 F0 86 FF 86 DB 86 FF 68 00 01 00 00 68 ?? ?? ?? ?? 6A 00 E8 FF 01 00 00 8A E4 6A 00 68 80 00 00 00 6A 03
ep_only = true
; format = pe

[DIE FreeJoiner [joiner_FreeJoiner.1]]
; src=DIE joiner_FreeJoiner.1 (joiner)
signature = E8 E1 FD FF FF 6A 00 E8 0C 00 00 00 FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25
ep_only = true
; format = pe

[DIE FreeJoiner [joiner_FreeJoiner.1]]
; src=DIE joiner_FreeJoiner.1 (joiner)
signature = 50 32 C4 8A C3 58 E8 DE FD FF FF 6A 00 E8 0D 00 00 00 CC FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25
ep_only = true
; format = pe

[DIE FreeJoiner [joiner_FreeJoiner.1]]
; src=DIE joiner_FreeJoiner.1 (joiner)
signature = 50 32 ?? 66 8B C3 58 E8 ?? FD FF FF 6A 00 E8 0D 00 00 00 CC FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25
ep_only = true
; format = pe

[DIE FreeJoiner [joiner_FreeJoiner.1]]
; src=DIE joiner_FreeJoiner.1 (joiner)
signature = 50 66 33 C3 66 8B C1 58 E8 AC FD FF FF 6A 00 E8 0D 00 00 00 CC FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25
ep_only = true
; format = pe

[DIE FreeJoiner [joiner_FreeJoiner.1]]
; src=DIE joiner_FreeJoiner.1 (joiner)
signature = 51 33 CB 86 C9 59 E8 9E FD FF FF 66 87 DB 6A 00 E8 0C 00 00 00 FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25
ep_only = true
; format = pe

[DIE Fuck n Joy [protector_Fuck_n_Joy.2]]
; src=DIE protector_Fuck_n_Joy.2 (protector)
signature = 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? FF 74 24 20 E8 8C 02 00 00 0B C0 0F 84 2C 01 00 00 89 85
ep_only = true
; format = pe

[DIE Fusion [protector_Fusion.2]]
; src=DIE protector_Fusion.2 (protector)
signature = 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8 09 03 00 00 68 ?? ?? ?? ?? E8 C7 02 00 00
ep_only = true
; format = pe

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = 31 ED 5E 89 E1 83 E4 ?? 50 54 52 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 51 56 68 ?? ?? ?? ?? E8
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 57 56 53 83 EC ?? 8B 74 24 ?? 8B 7C 24 ?? 8B 5C 24 ?? B8 ?? ?? ?? ?? 85 C0 0F 84 ?? ?? ?? ?? 8B 0D ?? ?? ?? ?? 85 C9 0F 94 C0 25 ?? ?? ?? ?? A3 ?? ?? ?? ?? 8B 54 24 ?? 8B 4C 24 ?? 8D 44 ?? ?? A3 ?? ?? ?? ?? 8B 54 24 ?? 89 15 ?? ?? ?? ?? 90
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 55 B8 ?? ?? ?? ?? 57 56 53 83 EC ?? 85 C0 8B 7C 24 ?? 8B B4 24 ?? ?? ?? ?? 8B 9C 24 ?? ?? ?? ?? 0F 84 ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? 31 C0 85 D2 0F 94 C0 8B 54 24 ?? 8B 4C 24 ?? A3 ?? ?? ?? ?? 8D 44 ?? ?? 8B 94 24 ?? ?? ?? ?? A3 ?? ?? ?? ?? 89 15 ?? ?? ?? ?? 66 90
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 55 89 E5 57 56 53 83 EC ?? 8B 7D ?? 8B 75 ?? 8B 5D ?? B8 ?? ?? ?? ?? 85 C0 0F 84 ?? ?? ?? ?? A1 ?? ?? ?? ?? 85 C0 0F 94 C0 25 ?? ?? ?? ?? A3
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 55 B8 ?? ?? ?? ?? 89 E5 57 56 53 83 EC ?? 85 C0 8B 7D ?? 8B 75 ?? 8B 5D ?? 74 ?? 31 C0 83 3D ?? ?? ?? ?? ?? 0F 94 C0
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 55 B8 ?? ?? ?? ?? 89 E5 57 56 53 83 EC ?? 85 C0 8B 7D ?? 8B 5D ?? 74 ?? 31 C0 8B 15 ?? ?? ?? ?? 85 D2 0F 94 C0
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 55 B8 ?? ?? ?? ?? 89 E5 57 56 53 83 EC ?? 85 C0 8B ?? ?? 8B 5D ?? 74 ?? 31 C0 83 3D ?? ?? ?? ?? ?? 0F 94 C0
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 55 BA ?? ?? ?? ?? 89 E5 57 56 53 81 EC ?? ?? ?? ?? 85 D2 0F 85 ?? ?? ?? ?? 8B 45 ?? 8B 4D ?? 89 15 ?? ?? ?? ?? 8D 54
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = 31 ED 55 89 E5 83 E4 ?? 8D 45 ?? 83 EC ?? 50 FF 75 ?? 52 E8 55 89 E5 57 56 53 83 EC ?? 8B 5D ?? 8B 7D ?? 8D 74 ?? ?? 89 35 ?? ?? ?? ?? 85 DB 7E ?? 8B 07 85 C0 74 ?? A3 ?? ?? ?? ?? 0F B6 10
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = 55 89 E5 56 53 83 EC ?? 83 E4 ?? 8B 5D ?? 89 D1 8D 74 ?? ?? 85 DB 89 35 ?? ?? ?? ?? 7E ?? 8B 45 ?? 85 C0 74 ?? A3 ?? ?? ?? ?? 0F B6 10
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = 55 57 56 53 E8 ?? ?? ?? ?? 81 C3 ?? ?? ?? ?? 83 EC ?? 8B 93 ?? ?? ?? ?? 8B 8B ?? ?? ?? ?? 8B 83 ?? ?? ?? ?? 8B 2A 8B 93 ?? ?? ?? ?? 89 0C 24 89 54 24 ?? 8B 93 ?? ?? ?? ?? 89 54 24 ?? EB
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = 55 89 E5 57 56 53 83 EC ?? 83 E4 ?? 8B 5D ?? 89 D7 8D 74 ?? ?? 85 DB 89 35 ?? ?? ?? ?? 7E ?? 8B 45 ?? 85 C0 74 ?? A3 ?? ?? ?? ?? 89 C1 0F B6 01
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = 55 89 E5 57 56 53 83 EC ?? 89 D1 8D 7D ?? 8B 5F ?? 8D 74 ?? ?? 89 35 ?? ?? ?? ?? 85 DB 7E ?? 83 7D ?? ?? 74 ?? 8B 45 ?? A3 ?? ?? ?? ?? 89 C2 80 38 ?? 74 ?? 8D B6 ?? ?? ?? ?? 8D BF ?? ?? ?? ?? 80 3A ?? 75 ?? 8D 42 ?? A3
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = 55 57 56 53 83 EC ?? 8B 74 24 ?? 8B 6C 24 ?? 8B 3E C7 45 ?? ?? ?? ?? ?? C7 44 24 ?? ?? ?? ?? ?? C7 44 24 ?? ?? ?? ?? ?? 8B 07 89 04 24 8D 44 24 ?? 89 44 24 ?? FF 57
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = 7C 29 0B 78 54 21 ?? ?? 38 ?? ?? ?? 94 21 FF ?? 7C 08 03 A6 90 ?? ?? ?? 3D ?? ?? ?? 85 ?? ?? ?? 48
ep_only = true
; format = elf

[DIE GCC [compiler_gcc.4]]
; src=DIE compiler_gcc.4 (compiler)
signature = 6A ?? 6A ?? 8B EC 52 B8 ?? ?? ?? ?? 85 C0 74
ep_only = true
; format = elf

[DIE GNAT [compiler_GNAT.4]]
; src=DIE compiler_GNAT.4 (compiler)
signature = 48 8B 05 ?? ?? ?? 00 C7 00 00 00 00 00 E9 ?? ?? FF FF 0F 1F 00 66 66 2E 0F 1F 84 00 00 00 00 00 E9 ?? ?? ?? 00 90 90
ep_only = true
; format = pe

[DIE GPInstall [installer_GPInstall.1]]
; src=DIE installer_GPInstall.1 (installer)
signature = 55 8B EC 83 C4 ?? 53 33 C0 89 45 ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 BA ?? ?? ?? ?? 33 C0 E8
ep_only = true
; format = pe

[DIE GPInstall [installer_GPInstall.1]]
; src=DIE installer_GPInstall.1 (installer)
signature = 55 8B EC 83 C4 ?? 53 56 57 33 C0 89 45 ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 BA ?? ?? ?? ?? 33 C0 E8
ep_only = true
; format = pe

[DIE GPInstall [installer_GPInstall.1]]
; src=DIE installer_GPInstall.1 (installer)
signature = 55 8B EC 33 C9 51 51 51 51 51 51 51 53 56 57 B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 BA ?? ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE GSplit Self-Uniting [other_GSplit.1]]
; src=DIE other_GSplit.1 (other)
signature = 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? E8 53 8B D8 33 C0 A3 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? A1 ?? ?? ?? ?? A3 ?? ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE GZip [sfx_GZip.1]]
; src=DIE sfx_GZip.1 (sfx)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 ?? ?? 53 56 57 89 65
ep_only = true
; format = pe

[DIE GameGuard [protector_GameGuard.2]]
; src=DIE protector_GameGuard.2 (protector)
signature = 31 FF 74 06 61 E9 4A 4D 50 30
ep_only = true
; format = pe

[DIE GeniCrypter [cryptor_GeniCrypter.2]]
; src=DIE cryptor_GeniCrypter.2 (cryptor)
signature = 48 83 EC 28 E8 47 05 00 00 48 83 C4 28 E9 6E FE FF FF CC CC CC CC
ep_only = true
; format = pe

[DIE Gentee Installer [installer_Gentee_Installer.1]]
; src=DIE installer_Gentee_Installer.1 (installer)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 8D 85 ?? ?? ?? ?? 56 33 DB 57 8D 8D ?? ?? ?? ?? 68 ?? ?? ?? ?? 89 5D ?? 51 89 45 ?? 53 FF 15
ep_only = true
; format = pe

[DIE Gentee Installer [installer_Gentee_Installer.1]]
; src=DIE installer_Gentee_Installer.1 (installer)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 EC ?? 53 56 57 89 65 ?? 33 DB 89 5D ?? 6A ?? FF 15
ep_only = true
; format = pe

[DIE Gentee Installer [installer_Gentee_Installer.1]]
; src=DIE installer_Gentee_Installer.1 (installer)
signature = 81 EC ?? ?? ?? ?? 53 56 57 55 68 ?? ?? ?? ?? 6A ?? 6A ?? FF 15 ?? ?? ?? ?? 8B F0 FF 15 ?? ?? ?? ?? 3D ?? ?? ?? ?? 75 ?? 56
ep_only = true
; format = pe

[DIE Gentee Installer [installer_Gentee_Installer.1]]
; src=DIE installer_Gentee_Installer.1 (installer)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 57 6A ?? FF 15 ?? ?? ?? ?? 68 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 85 C0 74 ?? 6A ?? A1 ?? ?? ?? ?? 50 FF 15 ?? ?? ?? ?? 8B F0 6A ?? 56 FF 15
ep_only = true
; format = pe

[DIE Ghost Installer [installer_Ghost_Installer.1]]
; src=DIE installer_Ghost_Installer.1 (installer)
signature = 60 BE ?? ?? ?? ?? 8D BE ?? ?? ?? ?? C7 87 ?? ?? ?? ?? ?? ?? ?? ?? 57 83 CD ?? EB
ep_only = true
; format = pe

[DIE GkSetup SFX [sfx_GkSetup.1]]
; src=DIE sfx_GkSetup.1 (sfx)
signature = 56 68 ?? ?? ?? ?? 33 F6 68 ?? ?? ?? ?? 56 FF 15 ?? ?? ?? ?? 56 FF 15 ?? ?? ?? ?? A3 ?? ?? ?? ?? E8 ?? ?? ?? ?? 85 C0 74 ?? A1
ep_only = true
; format = pe

[DIE GkSetup SFX [sfx_GkSetup.1]]
; src=DIE sfx_GkSetup.1 (sfx)
signature = 56 33 F6 56 FF 15 ?? ?? ?? ?? A3 ?? ?? ?? ?? E8 ?? ?? ?? ?? 85 C0 74 ?? A1 ?? ?? ?? ?? 8B 40 ?? 48
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 48 8D 74 24 08 48 8B 3C 24 48 8D 05 10 00 00 00 FF E0 CC CC CC CC CC CC CC CC CC CC CC CC CC CC
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 83 EC 0C 8B 44 24 0C 8D 5C 24 10 89 44 24 04 89 5C 24 08 C7 04 24 FF FF FF FF E9 01 00 00 00 CC
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 0B D8 FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 5C 24 04 64 C7 05 34 00 00 00 00 00 00 00 89
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 2B C7 FF FF CC CC CC CC CC CC CC CC CC CC CC 51 48 8B 01 48 8B 71 10 48 8B 49 08 65 48 8B 3C
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 8B C8 FF FF CC CC CC CC CC CC CC CC CC CC CC 51 48 8B 01 48 8B 71 10 48 8B 49 08 65 48 8B 3C
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 0B D9 FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 5C 24 04 64 C7 05 34 00 00 00 00 00 00 00 89
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 8B DB FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 5C 24 04 64 C7 05 34 00 00 00 00 00 00 00 89
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 DB C5 FF FF CC CC CC CC CC CC CC CC CC CC CC 51 48 8B 01 48 8B 71 10 48 8B 49 08 65 48 8B 3C
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 EB C5 FF FF CC CC CC CC CC CC CC CC CC CC CC 51 48 8B 01 48 8B 71 10 48 8B 49 08 65 48 8B 3C
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 9B DB FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 5C 24 04 64 C7 05 34 00 00 00 00 00 00 00 89
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 8B C4 FF FF CC CC CC CC CC CC CC CC CC CC CC 51 48 8B 01 48 8B 71 10 48 8B 49 08 65 48 8B 3C
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 9B DA FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 5C 24 04 64 C7 05 34 00 00 00 00 00 00 00 89
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 2B C5 FF FF CC CC CC CC CC CC CC CC CC CC CC 51 48 8B 01 48 8B 71 10 48 8B 49 08 65 48 8B 3C
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 CB DA FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 5C 24 04 64 C7 05 34 00 00 00 00 00 00 00 89
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 CB C3 FF FF CC CC CC CC CC CC CC CC CC CC CC 51 48 8B 01 48 8B 71 10 48 8B 49 08 65 48 8B 3C
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 CB D9 FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 5C 24 04 64 C7 05 34 00 00 00 00 00 00 00 89
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 CB D8 FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 5C 24 04 64 C7 05 34 00 00 00 00 00 00 00 89
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 CB C1 FF FF CC CC CC CC CC CC CC CC CC CC CC 51 48 8B 01 48 8B 71 10 48 8B 49 08 65 48 8B 3C
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 ?? ?? FF FF CC CC CC CC CC CC CC CC CC CC CC 51 48 8B 01 48 8B 71 10 48 8B 49 08 65 48 8B 3C 25 30 00 00 00 C7 47 68 00 00 00 00
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 ?? ?? FF FF CC CC CC CC CC CC CC CC CC CC CC 83 EC 28 89 5C 24 1C 89 6C 24 10 89 74 24 14 89 7C 24 18 89 04 24 89 4C 24 04 E8
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 48 8B 3C 24 48 8D 74 24 08 E9 48 89 F8 48 89 F3 48 83 EC 28 48 83 E4 F0
ep_only = true
; format = pe

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 48 8D 74 24 08 48 8B 3C 24 B8 10 17 42 00 FF E0 B8 70 F9 41 00 FF E0 00 00 00 00 00 00 00 00 00
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 48 8D 74 24 08 48 8B 3C 24 B8 90 7F 42 00 FF E0 B8 00 56 42 00 FF E0 00 00 00 00 00 00 00 00 00
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 48 8D 74 24 08 48 8B 3C 24 B8 C0 7F 42 00 FF E0 B8 30 56 42 00 FF E0 00 00 00 00 00 00 00 00 00
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 48 8D 74 24 08 48 8B 3C 24 B8 E0 7F 42 00 FF E0 B8 50 56 42 00 FF E0 00 00 00 00 00 00 00 00 00
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 48 8D 74 24 08 48 8B 3C 24 48 8D 05 10 00 00 00 FF E0 00 00 00 00 00 00 00 00 00 00 00 00 00 00
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 2B C9 FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 7C 24 08 B8 E7 00 00 00 0F 05 C3 CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 CB C6 FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 7C 24 08 B8 E7 00 00 00 0F 05 C3 CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 DB C6 FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 7C 24 08 B8 E7 00 00 00 0F 05 C3 CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 2B C6 FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 7C 24 08 B8 E7 00 00 00 0F 05 C3 CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 2B C4 FF FF CC CC CC CC CC CC CC CC CC CC CC 8B 7C 24 08 B8 E7 00 00 00 0F 05 C3 CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 1B CB FF FF CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 5B CA FF FF CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 3B C6 FF FF CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 FB C5 FF FF CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 9B C8 FF FF CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 5B C5 FF FF CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 BB C8 FF FF CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 DB C8 FF FF CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 1B C7 FF FF CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 5B C8 FF FF CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 7B C8 FF FF CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 48 31 ED 48 89 E7 48 8D 35 ?? ?? ?? ?? 48 83 E4 ?? E8 ?? ?? ?? ?? 8B 37 48 8D 57 ?? 49 C7 C0
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 31 ED 49 89 D1 5E 48 89 E2 48 83 E4 ?? 50 54 49 C7 C0 ?? ?? ?? ?? 48 C7 C1 ?? ?? ?? ?? 48 C7 C7
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 83 EC 08 8B 44 24 08 8D 5C 24 0C 89 04 24 89 5C 24 04 E8 79 02 FF FF E8 04 00 00 00 CD 03 00 00
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 83 EC 08 8B 44 24 08 8D 5C 24 0C 89 04 24 89 5C 24 04 E8 F9 77 FE FF E8 04 00 00 00 CD 03 00 00
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 83 EC 08 8B 44 24 08 8D 5C 24 0C 89 04 24 89 5C 24 04 E8 E9 77 FE FF E8 04 00 00 00 CD 03 00 00
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 83 EC 08 8B 44 24 08 8D 5C 24 0C 89 04 24 89 5C 24 04 E8 C9 77 FE FF E8 04 00 00 00 CD 03 00 00
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 83 EC 08 8B 44 24 08 8D 5C 24 0C 89 04 24 89 5C 24 04 E8 99 32 FF FF E8 04 00 00 00 CD 03 00 00
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 83 EC 08 8B 44 24 08 8D 5C 24 0C 89 04 24 89 5C 24 04 E8 09 00 00 00 CD 03 00 00 00 00 00 00 00
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 83 EC 08 8B 44 24 08 8D 5C 24 0C 89 04 24 89 5C 24 04 E8 09 00 00 00 CD 03 CC CC CC CC CC CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 ?? ?? FF FF CC CC CC CC CC CC CC CC CC CC CC B8 FC 00 00 00 8B 5C 24 04 CD 80 CD 03 C3 CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 EB D8 FF FF CC CC CC CC CC CC CC CC CC CC CC B8 FC 00 00 00 8B 5C 24 04 CD 80 CD 03 C3 CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 6B DB FF FF CC CC CC CC CC CC CC CC CC CC CC B8 FC 00 00 00 8B 5C 24 04 CD 80 CD 03 C3 CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 7B ?? FF FF CC CC CC CC CC CC CC CC CC CC CC B8 FC 00 00 00 8B 5C 24 04 CD 80 CD 03 C3 CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 9B FF FF CC CC CC CC CC CC CC CC CC CC CC B8 FC 00 00 00 8B 5C 24 04 CD 80 CD 03 C3 CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 9B D9 FF FF CC CC CC CC CC CC CC CC CC CC CC B8 FC 00 00 00 8B 5C 24 04 CD 80 CD 03 C3 CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 AB DC FF FF CC CC CC CC CC CC CC CC CC CC CC B8 01 00 00 00 8B 5C 24 04 CD 80 CD 03 C3 CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 DB DC FF FF CC CC CC CC CC CC CC CC CC CC CC B8 01 00 00 00 8B 5C 24 04 CD 80 CD 03 C3 CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 2B DE FF FF CC CC CC CC CC CC CC CC CC CC CC B8 01 00 00 00 8B 5C 24 04 CD 80 CD 03 C3 CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 ?? DD FF FF CC CC CC CC CC CC CC CC CC CC CC B8 01 00 00 00 8B 5C 24 04 CD 80 CD 03 C3 CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = E9 ?? ?? FF FF ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? CC CC
ep_only = true
; format = elf

[DIE Go [compiler_Go.4]]
; src=DIE compiler_Go.4 (compiler)
signature = 00 00 9D E5 04 10 8D E2 04 40 9F E5 00 F0 84 E2 FE FF FF EA
ep_only = true
; format = elf

[DIE Gremlin Software Patcher/Updater [installer_Gremlin_Patcher.1]]
; src=DIE installer_Gremlin_Patcher.1 (installer)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 C4 ?? 53 56 57 89 65 ?? FF 15
ep_only = true
; format = pe

[DIE HASP HL/SRM [protection_HASP_HL_Protection.5]]
; src=DIE protection_HASP_HL_Protection.5 (protection)
signature = 55 8B EC 53 56 57 60 8B C4 A3 ?? ?? ?? ?? B8 ?? ?? ?? ?? 2B 05 ?? ?? ?? ?? A3 ?? ?? ?? ?? 83 3D ?? ?? ?? ?? ?? 74 ?? 8B 0D ?? ?? ?? ?? 51 FF 15
ep_only = true
; format = pe

[DIE HASP HL/SRM [protection_HASP_HL_Protection.5]]
; src=DIE protection_HASP_HL_Protection.5 (protection)
signature = 57 56 53 51 E8 01 00 00 00 ?? 58 05 ?? ?? ?? ?? 50 8B 30 03 F0 2B C0 8B FE 66 AD
ep_only = true
; format = pe

[DIE HASP HL/SRM [protection_HASP_HL_Protection.5]]
; src=DIE protection_HASP_HL_Protection.5 (protection)
signature = 55 8B EC 53 56 57 60 8B C4 A3 ?? ?? ?? ?? B8 ?? ?? ?? ?? 2B 05 ?? ?? ?? ?? A3 ?? ?? ?? ?? 83 3D ?? ?? ?? ?? ?? 0F 84 ?? ?? ?? ?? A1 ?? ?? ?? ?? 50 FF 15
ep_only = true
; format = pe

[DIE HASP HL/SRM [protection_HASP_HL_Protection.5]]
; src=DIE protection_HASP_HL_Protection.5 (protection)
signature = 57 50 56 9C 53 51 52 41 50 41 51 48 8D 05 ?? ?? ?? ?? 48 8B 30 48 03 F0 48 2B C0 48 8B FE 66 AD
ep_only = true
; format = pe

[DIE HASP Protection [protector_HASP.2]]
; src=DIE protector_HASP.2 (protector)
signature = 6A ?? 60 2E FF 35 ?? ?? ?? ?? 2E FF 35 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 66 83 C4 ?? 2E FF 35 ?? ?? ?? ?? 2E FF 35 ?? ?? ?? ?? B8 ?? ?? ?? ?? 83 C0 ?? 50
ep_only = true
; format = pe

[DIE HTML Executable [packer_HTML_executable.1]]
; src=DIE packer_HTML_executable.1 (packer)
signature = 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? E8 53 8B D8 33 C0 A3 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? A3
ep_only = true
; format = pe

[DIE HTML Executable [packer_HTML_executable.1]]
; src=DIE packer_HTML_executable.1 (packer)
signature = 55 8B EC B9 ?? ?? ?? ?? 6A ?? 6A ?? 49 75 ?? 53 56 57 B8 ?? ?? ?? ?? E8 53 8B D8 33 C0 A3 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? A3
ep_only = true
; format = pe

[DIE Hamrick Software - VueScan Installer [installer_Hamrick_Software_installer.1]]
; src=DIE installer_Hamrick_Software_installer.1 (installer)
signature = 48 83 EC ?? E8 48 89 5C 24 ?? 55 48 8B EC 48 83 EC ?? 48 8B 05 ?? ?? ?? ?? 48 BB ?? ?? ?? ?? ?? ?? ?? ?? 48 3B C3 75 ?? 33 C0
ep_only = true
; format = pe

[DIE Hide&Protect [protector_Hide&Protect.2]]
; src=DIE protector_Hide&Protect.2 (protector)
signature = 90 90 90 E9 ?? ?? ?? ?? 00 00 00 00 00 00 00 00
ep_only = true
; format = pe

[DIE HidePE by BGCorp [protector_HidePE.2]]
; src=DIE protector_HidePE.2 (protector)
signature = 68 6F 40 67 48 5E 68 ?? ?? ?? ?? 67 49 4E 68 ?? ?? ?? ?? 50 46 6F
ep_only = true
; format = pe

[DIE HidePE by BGCorp [protector_HidePE.2]]
; src=DIE protector_HidePE.2 (protector)
signature = 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 EB 06 00 90 90 90 90 90 90 90 90 EB 08 E8 90 00 00 00 66 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 51 66 90 90 90 59 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 EB 02 00 00 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 EB 02 E2 90 90 90 EB 08 82 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 EB 02 00 01
ep_only = true
; format = pe

[DIE HidePE by BGCorp [protector_HidePE.2]]
; src=DIE protector_HidePE.2 (protector)
signature = ?? BA ?? ?? ?? ?? B8 ?? ?? ?? ?? 89 02 83 C2 04 B8 ?? ?? ?? ?? 89 02 83 C2 04 B8 ?? ?? ?? ?? 89 02 83 C2 F8 FF E2 5C 72 5C 6E 2D 3D 5B 20 48 69 64 65 50 45 20 62 79 20 42 48 43 6F 72 70 20 5D 3D 2D
ep_only = true
; format = pe

[DIE Huan [cryptor_Huan.2]]
; src=DIE cryptor_Huan.2 (cryptor)
signature = 48 83 EC 28 E8 ?? ?? ?? ?? 48 83 C4 28 E9 ?? ?? ?? ?? CC CC 40 53 48 83 EC ?? 48 8B D9 33 C9 FF 15 ?? ?? ?? ?? 48 8B CB FF 15 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 48 8B C8 BA ?? ?? ?? ?? 48 83 C4 ?? 5B 48 FF 25 ?? ?? ?? ?? 48 89 4C 24
ep_only = true
; format = pe

[DIE Hyperion [cryptor_Hyperion.2]]
; src=DIE cryptor_Hyperion.2 (cryptor)
signature = E8 08 00 00 00 6A 00 FF 15 50 ?? ?? 00 55 89 E5 81 EC 2C 01 00 00 8D 45 D8 89 45 D4
ep_only = true
; format = pe

[DIE IBM VisualAge C/C++ [compiler_IBM_VisualAge_C.6]]
; src=DIE compiler_IBM_VisualAge_C.6 (compiler)
signature = 55 8B EC 68 ?? ?? ?? ?? 64 FF 35 ?? ?? ?? ?? 64 89 25 ?? ?? ?? ?? 83 EC 04 57 E8 DB E3 C3
ep_only = true
; format = pe

[DIE IBM VisualAge C/C++ [compiler_IBM_VisualAge_C.6]]
; src=DIE compiler_IBM_VisualAge_C.6 (compiler)
signature = 83 EC ?? 83 7C 24 ?? ?? 75 ?? FF 15 ?? ?? ?? ?? 85 C0 75 ?? 33 C0 E8
ep_only = true
; format = pe

[DIE IBM VisualAge C/C++ [compiler_IBM_VisualAge_C.6]]
; src=DIE compiler_IBM_VisualAge_C.6 (compiler)
signature = 83 EC ?? 83 7C 24 ?? ?? 75 ?? E8 ?? ?? ?? ?? 85 C0 0F 85 ?? ?? ?? ?? 33 C0 E8
ep_only = true
; format = pe

[DIE IBM VisualAge C/C++ [compiler_IBM_VisualAge_C.6]]
; src=DIE compiler_IBM_VisualAge_C.6 (compiler)
signature = 53 57 83 EC ?? E8 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 85 C0 75 ?? 83 C4 ?? B8
ep_only = true
; format = pe

[DIE IBM VisualAge C/C++ [compiler_IBM_VisualAge_C.6]]
; src=DIE compiler_IBM_VisualAge_C.6 (compiler)
signature = 55 8B EC 68 ?? ?? ?? ?? 64 FF 35 ?? ?? ?? ?? 64 89 25 ?? ?? ?? ?? E8 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 83 EC 04 B8 ?? ?? ?? ?? E8 B8 01 00 00 00 C3
ep_only = true
; format = pe

[DIE IBM VisualAge C/C++ [compiler_IBM_VisualAge_C.6]]
; src=DIE compiler_IBM_VisualAge_C.6 (compiler)
signature = 55 8B EC 8B 45 ?? 83 F8 ?? 74 ?? 85 C0 74 ?? EB ?? 6A 00 6A 00 6A 00 FF 15
ep_only = true
; format = pe

[DIE IBM VisualAge COBOL [compiler_IBM_VisualAge_COBOL.6]]
; src=DIE compiler_IBM_VisualAge_COBOL.6 (compiler)
signature = 55 8B EC 81 EC ?? ?? ?? ?? E8 55 8B EC B8 ?? ?? ?? ?? 2D ?? ?? ?? ?? 8B 40 ?? C9 C3
ep_only = true
; format = pe

[DIE IBM VisualAge COBOL [compiler_IBM_VisualAge_COBOL.6]]
; src=DIE compiler_IBM_VisualAge_COBOL.6 (compiler)
signature = 55 8B EC 68 ?? ?? ?? ?? 64 FF 35 ?? ?? ?? ?? 64 89 25 ?? ?? ?? ?? E8 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE IBM VisualAge PL/I [compiler_IBM_VisualAge_PL_I.6]]
; src=DIE compiler_IBM_VisualAge_PL_I.6 (compiler)
signature = 55 8B FC 83 E4 ?? 8B EC 33 C0 8D 15 ?? ?? ?? ?? 8D 0D ?? ?? ?? ?? 51 52 50 E8
ep_only = true
; format = pe

[DIE ICrypt [protector_ICrypt.2]]
; src=DIE protector_ICrypt.2 (protector)
signature = 55 8B EC 83 C4 EC 53 56 57 33 C0 89 45 EC B8 70 3B 00 10 E8 3C FA FF FF 33 C0 55 68 6C 3C 00
ep_only = true
; format = pe

[DIE ID Application Protector (NoNamePacker) [protector_ID_Application_Protector_NoNamePacker.2]]
; src=DIE protector_ID_Application_Protector_NoNamePacker.2 (protector)
signature = 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? B9 ?? ?? ?? ?? 81 E9 ?? ?? ?? ?? 89 EA 81 C2 ?? ?? ?? ?? 8D 3A 89 FE 31 C0 E9 D3 02 00 00 CC CC CC CC E9 CA 02 00 00 43 3A 5C 5C 57 69 6E 64 6F 77 73 5C 5C 53 6F 66 74 57 61 72 65 50 72 6F 74 65 63 74 6F 72 5C 5C
ep_only = true
; format = pe

[DIE IMPostor Pack.2.sg [IMPostor Pack.2]]
; src=DIE IMPostor Pack.2 ()
signature = BE ?? ?? ?? ?? 83 C6 01 FF E6 00 00 00 00 ?? ?? 00 00 00 00 00 00 00 00 00 ?? ?? ?? 00 ?? 02 ?? ?? 00 10 00 00 00 02 00
ep_only = true
; format = pe

[DIE INCrypter [cryptor_INCrypter.2]]
; src=DIE cryptor_INCrypter.2 (cryptor)
signature = 60 64 A1 30 00 00 00 8B 40 0C 8B 40 0C 8D 58 20 C7 03 00 00 00 00 E8 00 00 00 00 5D 81 ED
ep_only = true
; format = pe

[DIE INFTool [sfx_INFTool.1]]
; src=DIE sfx_INFTool.1 (sfx)
signature = 55 8B EC 83 C4 ?? E8 E8 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? 89 05 ?? ?? ?? ?? E8 ?? ?? ?? ?? 89 05 ?? ?? ?? ?? C7 05
ep_only = true
; format = pe

[DIE IProtect [protector_IProtect.2]]
; src=DIE protector_IProtect.2 (protector)
signature = EB 33 2E 46 55 58 4C 6F 61 64 4C 69 62 72 61 72 79 41 00
ep_only = true
; format = pe

[DIE IProtect [protector_IProtect.2]]
; src=DIE protector_IProtect.2 (protector)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 46 78 4C 69 62 2E 64 6C 6C 00
ep_only = true
; format = pe

[DIE IProtect [protector_IProtect.2]]
; src=DIE protector_IProtect.2 (protector)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 46 78 53 75 62 2E 64 6C 6C 00
ep_only = true
; format = pe

[DIE Inno Setup Module [installer_Inno_Setup_Module.1]]
; src=DIE installer_Inno_Setup_Module.1 (installer)
signature = 55 8B EC 83 C4 ?? 53 56 57 33 C0 89 45 ?? 89 45
ep_only = true
; format = pe

[DIE Inno Setup Module [installer_Inno_Setup_Module.1]]
; src=DIE installer_Inno_Setup_Module.1 (installer)
signature = 55 8B EC 83 C4 ?? E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE Inquartos Obfuscator [protector_Inquartos_Obfuscator.2]]
; src=DIE protector_Inquartos_Obfuscator.2 (protector)
signature = E8 BB ?? ?? ?? ?? E8 E8 33 C0 64 FF 30 64 89 20 4B CC C3
ep_only = true
; format = pe

[DIE Install Factory [installer_Install_Factory.1]]
; src=DIE installer_Install_Factory.1 (installer)
signature = 55 89 E5 53 83 EC ?? 55 B8 ?? ?? ?? ?? 50 50 68 ?? ?? ?? ?? 64 FF 35 ?? ?? ?? ?? 64 89 25 ?? ?? ?? ?? 83 EC ?? 83 E4 ?? 68
ep_only = true
; format = pe

[DIE Install4j Installer [installer_Install4j_installer.1]]
; src=DIE installer_Install4j_installer.1 (installer)
signature = E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? BB ?? ?? ?? ?? 3B C7 74
ep_only = true
; format = pe

[DIE Install4j Installer [installer_Install4j_installer.1]]
; src=DIE installer_Install4j_installer.1 (installer)
signature = 48 83 EC ?? E8 48 89 5C 24 ?? 57 48 83 EC ?? 48 8B 05 ?? ?? ?? ?? 48 83 64 24 ?? ?? 48 BF ?? ?? ?? ?? ?? ?? ?? ?? 48 3B C7 74
ep_only = true
; format = pe

[DIE InstallAnywhere [installer_InstallAnywhere.1]]
; src=DIE installer_InstallAnywhere.1 (installer)
signature = 60 BE ?? ?? ?? ?? 8D BE 00 70 FD FF 57 83 CD FF EB 10 90 90 90 90 90 90 8A 06 46 88 07 47 01 DB 75 07 8B 1E 83 EE FC 11 DB 72 ED B8 01 00 00 00 01 DB 75 07
ep_only = true
; format = pe

[DIE InstallAnywhere [installer_InstallAnywhere.1]]
; src=DIE installer_InstallAnywhere.1 (installer)
signature = 6A ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? BF ?? ?? ?? ?? 8B C7 E8 ?? ?? ?? ?? 89 65 ?? 8B F4 89 3E 56 FF 15 ?? ?? ?? ?? 8B 4E ?? 89 0D
ep_only = true
; format = pe

[DIE InstallAnywhere [installer_InstallAnywhere.1]]
; src=DIE installer_InstallAnywhere.1 (installer)
signature = 48 83 EC ?? E8 48 89 5C 24 ?? 55 48 8B EC 48 83 EC ?? 48 8B ?? ?? ?? ?? ?? 48 83 65 ?? ?? 48 BB ?? ?? ?? ?? ?? ?? ?? ?? 48 3B C3 75
ep_only = true
; format = pe

[DIE InstallAnywhere [installer_InstallAnywhere.1]]
; src=DIE installer_InstallAnywhere.1 (installer)
signature = E8 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B C7 74 ?? 85 C6 74 ?? F7
ep_only = true
; format = pe

[DIE InstallShield [installer_InstallShield.1]]
; src=DIE installer_InstallShield.1 (installer)
signature = 55 8B EC 83 EC 44 56 FF 15 ?? ?? ?? ?? 8B F0 85 F6 75 08 6A FF FF 15 ?? ?? ?? ?? 8A 06 57 8B 3D
ep_only = true
; format = pe

[DIE InstallShield [installer_InstallShield.1]]
; src=DIE installer_InstallShield.1 (installer)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 EC ?? 53 56 57 89 65 ?? FF 15 ?? ?? ?? ?? 33 D2
ep_only = true
; format = pe

[DIE InstallShield [installer_InstallShield.1]]
; src=DIE installer_InstallShield.1 (installer)
signature = E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? BB ?? ?? ?? ?? 3B C7 74 ?? 85 C3 74 ?? F7
ep_only = true
; format = pe

[DIE InstallShield [installer_InstallShield.1]]
; src=DIE installer_InstallShield.1 (installer)
signature = E8 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE InstallUs [installer_InstallUs.1]]
; src=DIE installer_InstallUs.1 (installer)
signature = 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? A1 ?? ?? ?? ?? 8B 00 BA ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 0D ?? ?? ?? ?? A1 ?? ?? ?? ?? 8B 00 8B 15
ep_only = true
; format = pe

[DIE Instyler [installer_instyler.1]]
; src=DIE installer_instyler.1 (installer)
signature = 55 8B EC 81 C4 ?? ?? ?? ?? 53 56 57 33 C0 89 85
ep_only = true
; format = pe

[DIE Intel C/C++ [compiler_Intel_C.6]]
; src=DIE compiler_Intel_C.6 (compiler)
signature = 83 EC ?? 56 FF 15 ?? ?? ?? ?? 8B F0 8A 06 3C ?? 75 ?? 8A 46 ?? 46 3C ?? 74 ?? 84 C0 74 ?? 8A 46 ?? 46 3C ?? 75 ?? 80 3E ?? 75 ?? 46 EB
ep_only = true
; format = pe

[DIE JDPack [packer_JDPack.2]]
; src=DIE packer_JDPack.2 (packer)
signature = 60 E8 00 00 00 00 5D 8B D5 81 ED ?? ?? ?? ?? 2B 95 ?? ?? ?? ?? 81 EA 06 ?? ?? ?? 89 95 ?? ?? ?? ?? 83 BD
ep_only = true
; format = pe

[DIE JDPack [packer_JDPack.2]]
; src=DIE packer_JDPack.2 (packer)
signature = 55 8B EC 6A FF 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 64 89 25 00 00 00 00 ?? ?? ?? E8 01 00 00 00
ep_only = true
; format = pe

[DIE JLabSoftware PolyCrypt PE [protector_PolyCrypt_PE.2]]
; src=DIE protector_PolyCrypt_PE.2 (protector)
signature = 60 E8 91 8B F4 AD FE C9 80 34 08 ?? E2 ?? C3
ep_only = true
; format = pe

[DIE Jar2Exe [protector_Jar2exe.1]]
; src=DIE protector_Jar2exe.1 (protector)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 EC ?? 53 56 57 89 65 ?? FF 15 ?? ?? ?? ?? 33 D2 8A D4 89 15 ?? ?? ?? ?? 8B C8 81 E1 ?? ?? ?? ?? 89 0D
ep_only = true
; format = pe

[DIE Jar2Exe [protector_Jar2exe.1]]
; src=DIE protector_Jar2exe.1 (protector)
signature = 48 83 EC ?? 48 89 5C 24 ?? 48 89 7C 24 ?? FF 15 ?? ?? ?? ?? 48 8B C8 33 D2 41 B8 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 48 8B D8 48 85 C0 75 ?? B8 ?? ?? ?? ?? E9
ep_only = true
; format = pe

[DIE Jar2Exe [protector_Jar2exe.1]]
; src=DIE protector_Jar2exe.1 (protector)
signature = EB A1 ?? ?? ?? ?? C1 E0 ?? A3 ?? ?? ?? ?? 52 6A ?? E8 ?? ?? ?? ?? 8B D0 E8 ?? ?? ?? ?? 5A E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? 59 68 ?? ?? ?? ?? 6A
ep_only = true
; format = pe

[DIE K!Cryptor [cryptor_KCryptor.2]]
; src=DIE cryptor_KCryptor.2 (cryptor)
signature = 55 8B EC 83 EC ?? 53 56 57 33 DB 53 FF 15 ?? ?? ?? ?? 8B 3D ?? ?? ?? ?? 89 45 ?? B8 ?? ?? ?? ?? FF 30 BE ?? ?? ?? ?? 56 E8 ?? ?? ?? ?? 68 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? 83 C4 ?? 6A ?? 68 ?? ?? ?? ?? 57 53 FF D0
ep_only = true
; format = pe

[DIE KByS [packer_KByS.2]]
; src=DIE packer_KByS.2 (packer)
signature = 60 E8 00 00 00 00 5E 83 EE 0A 8B 06 03 C2 8B 08 89 4E F3 83 EE 0F 56 52 8B F0 AD AD 03 C2 8B D8 6A 04 BF 00 10 00 00
ep_only = true
; format = pe

[DIE KByS [packer_KByS.2]]
; src=DIE packer_KByS.2 (packer)
signature = 68 ?? ?? ?? ?? 90 B8 ?? ?? ?? ?? C3 60 8B 74 24 ?? 8B 7C 24
ep_only = true
; format = pe

[DIE KGCrypt [protector_KGCrypt.2]]
; src=DIE protector_KGCrypt.2 (protector)
signature = E8 ?? ?? ?? ?? 5D 81 ED ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 84 C0 74 ?? 64 A1 ?? ?? ?? ?? 0B C0 74
ep_only = true
; format = pe

[DIE KRZIP [sfx_KRZIP_SFX.2]]
; src=DIE sfx_KRZIP_SFX.2 (sfx)
signature = 55 8B EC 83 C4 ?? 53 56 57 33 C0 89 45 ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 A1 ?? ?? ?? ?? 83 78
ep_only = true
; format = pe

[DIE KaOs PE-DLL eXecutable Undetecter [protector_KaOs_PE-DLL_eXecutable_Undetecter.2]]
; src=DIE protector_KaOs_PE-DLL_eXecutable_Undetecter.2 (protector)
signature = 60 FC 0F B6 05 ?? ?? ?? ?? 85 C0 75
ep_only = true
; format = pe

[DIE KaOs PE-DLL eXecutable Undetecter [protector_KaOs_PE-DLL_eXecutable_Undetecter.2]]
; src=DIE protector_KaOs_PE-DLL_eXecutable_Undetecter.2 (protector)
signature = FC 0F B6 05 ?? ?? ?? ?? 85 C0 75
ep_only = true
; format = pe

[DIE Konekt Protector [protector_Konekt_Protector.2]]
; src=DIE protector_Konekt_Protector.2 (protector)
signature = FC 55 50 E8 5D 50 E8 EB 58 EB 40 EB FF E0
ep_only = true
; format = pe

[DIE Krypton [protector_Krypton.2]]
; src=DIE protector_Krypton.2 (protector)
signature = 54 E8 ?? ?? ?? ?? 5D 8B C5 81 ED ?? ?? ?? ?? 2B 85
ep_only = true
; format = pe

[DIE Krypton [protector_Krypton.2]]
; src=DIE protector_Krypton.2 (protector)
signature = 54 E8 00 00 00 00 5D 8B C5 81 ED ?? ?? ?? ?? 2B 85 ?? ?? ?? ?? 83 E8 06
ep_only = true
; format = pe

[DIE Krypton [protector_Krypton.2]]
; src=DIE protector_Krypton.2 (protector)
signature = 54 E8 00 00 00 00 5D 8B C5 81 ED ?? ?? ?? ?? 2B 85 ?? ?? ?? ?? EB
ep_only = true
; format = pe

[DIE LARP [protector_LARP.2]]
; src=DIE protector_LARP.2 (protector)
signature = E8 E8 E8 E8 5D 81 ED ?? ?? ?? ?? 83 04 24 ?? 83 C4 ?? FF 64 24
ep_only = true
; format = pe

[DIE LCC-Win32 [compiler_LCC-Win32.4]]
; src=DIE compiler_LCC-Win32.4 (compiler)
signature = 64 A1 ?? ?? ?? ?? 55 89 E5 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 50 64 89 ?? ?? ?? ?? ?? 83 EC ?? 53 56 57 89
ep_only = true
; format = pe

[DIE Lahey Fortran 90 [compiler_Lahey_Fortran_90.4]]
; src=DIE compiler_Lahey_Fortran_90.4 (compiler)
signature = EB B8 ?? ?? ?? ?? A3 ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? 6A ?? E8 55 8B EC FF 75 ?? E8 ?? ?? ?? ?? 59 5D C3
ep_only = true
; format = pe

[DIE Lahey Fortran 90 [compiler_Lahey_Fortran_90.4]]
; src=DIE compiler_Lahey_Fortran_90.4 (compiler)
signature = 55 8B EC 8B 45 ?? 83 E8 ?? 72 ?? 74 ?? 48 74 ?? 48 74 ?? EB ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 59 E8
ep_only = true
; format = pe

[DIE LameCrypt [protector_LameCrypt.2]]
; src=DIE protector_LameCrypt.2 (protector)
signature = 60 66 9C BB ?? ?? ?? ?? 80 B3 ?? ?? ?? ?? 90 4B 83 FB FF 75 F3 66 9D 61
ep_only = true
; format = pe

[DIE LaserLock [protector_LaserLock.2]]
; src=DIE protector_LaserLock.2 (protector)
signature = EB EB 50 55 E8 5D 50 8B C5 81 ED ?? ?? ?? ?? 2D ?? ?? ?? ?? 3E 2B 85 ?? ?? ?? ?? 3E 89 85 ?? ?? ?? ?? 60 8D 85 ?? ?? ?? ?? 50 8D 9D ?? ?? ?? ?? 2B D8 53
ep_only = true
; format = pe

[DIE MEW [packer_MEW.2]]
; src=DIE packer_MEW.2 (packer)
signature = 33 C0 E9 BE ?? ?? ?? ?? AC 91 AD 95 AD 92 AD 51 56 87 F2 97 FC B2 ?? 33 DB A4 B3 ?? FF 55
ep_only = true
; format = pe

[DIE MEW [packer_MEW.2]]
; src=DIE packer_MEW.2 (packer)
signature = E9 ?? ?? ?? ?? 00 00 00 02 00 00 00 0C
ep_only = true
; format = pe

[DIE MEW [packer_MEW.2]]
; src=DIE packer_MEW.2 (packer)
signature = E9 BE ?? ?? ?? ?? 8B DE AD AD 50 AD 97 B2
ep_only = true
; format = pe

[DIE MEW [packer_MEW.2]]
; src=DIE packer_MEW.2 (packer)
signature = BE 5B 00 ?? ?? AD 91 AD 93 53 AD 96 56 5F AC C0 C0
ep_only = true
; format = pe

[DIE MEW [packer_MEW.2]]
; src=DIE packer_MEW.2 (packer)
signature = 2B C0 E9 D0 90 FF FF 6A E0 E8 38 2B 23 70 0E A3 1C 50 40 18 18 68 24 51 10 07 E5 65 F8 E8 AF 70 22 DD 15 D8 02 3B 55 8B 00 EC 53 57 56 81 7D 0C 10 60
ep_only = true
; format = pe

[DIE MPRESS [packer_MPRESS.2]]
; src=DIE packer_MPRESS.2 (packer)
signature = 57 56 53 51 52 55 E8 E8 58 05 ?? ?? ?? ?? 8B 30 03 F0 2B C0 8B FE 66 AD C1 E0 ?? 8B C8 AD 2B C8 03 F1 8B C8 49 8A 44 39 ?? 74 ?? 88 04 31 EB
ep_only = true
; format = pe

[DIE MPRESS [packer_MPRESS.2]]
; src=DIE packer_MPRESS.2 (packer)
signature = 60 E8 E8 58 05 ?? ?? ?? ?? 8B 30 03 F0 2B C0 8B FE 66 AD C1 E0 ?? 8B C8 AD 2B C8 03 F1 8B C8 49 8A 44 39 ?? 74 ?? 88 04 31 EB
ep_only = true
; format = pe

[DIE MPRESS [packer_MPRESS.2]]
; src=DIE packer_MPRESS.2 (packer)
signature = 60 E8 58 05 ?? ?? ?? ?? 8B 30 03 F0 2B C0 8B FE 66 AD C1 E0 ?? 8B C8 50 AD 2B C8 03 F1 8B C8 57 49 8A 44 39 ?? 74 ?? 88 04 31 EB
ep_only = true
; format = pe

[DIE MPRESS [packer_MPRESS.2]]
; src=DIE packer_MPRESS.2 (packer)
signature = 60 E8 58 05 ?? ?? ?? ?? 8B 30 03 F0 2B C0 8B FE 66 AD C1 E0 ?? 8B C8 50 AD 2B C8 03 F1 8B C8 57 51 49 8A 44 39 ?? 74 ?? 88 04 31 EB
ep_only = true
; format = pe

[DIE MPRESS [packer_MPRESS.2]]
; src=DIE packer_MPRESS.2 (packer)
signature = 60 E8 58 05 ?? ?? ?? ?? 8B 30 03 F0 2B C0 8B FE 66 AD C1 E0 ?? 8B C8 50 AD 2B C8 03 F1 8B C8 57 51 49 8A 44 39 ?? 88 04 31 75
ep_only = true
; format = pe

[DIE MPRESS [packer_MPRESS.2]]
; src=DIE packer_MPRESS.2 (packer)
signature = 57 56 53 51 52 41 50 E8 48 8D 05 ?? ?? ?? ?? 48 8B 30 48 03 F0 48 2B C0 48 8B FE 66 AD C1 E0 ?? 48 8B C8 AD 2B C8 48 03 F1 8B C8 FF C9 8A 44 39 ?? 74 ?? 88 04 31 EB
ep_only = true
; format = pe

[DIE MPRESS [packer_MPRESS.2]]
; src=DIE packer_MPRESS.2 (packer)
signature = 57 56 53 51 52 41 50 48 8D 05 ?? ?? ?? ?? 48 8B 30 48 03 F0 48 2B C0 48 8B FE 66 AD C1 E0 ?? 48 8B C8 50 AD 2B C8 48 03 F1 8B C8 57 FF C9 8A 44 39 ?? 74 ?? 88 04 31 EB
ep_only = true
; format = pe

[DIE MPRESS [packer_MPRESS.2]]
; src=DIE packer_MPRESS.2 (packer)
signature = 57 56 53 51 52 41 50 48 8D 05 ?? ?? ?? ?? 48 8B 30 48 03 F0 48 2B C0 48 8B FE 66 AD C1 E0 ?? 48 8B C8 50 AD 2B C8 48 03 F1 8B C8 57 44 8B C1 FF C9 8A 44 39 ?? 88 04 31 75
ep_only = true
; format = pe

[DIE MSLRH [protector_MSLRH.2]]
; src=DIE protector_MSLRH.2 (protector)
signature = 55 8B EC 6A FF 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 64 89 25 00 00 00 00 64 8F 05 00 00 00 00 83 C4 0C 5D EB 05 E8 EB 04 40 00 EB FA E8 0A 00 00 00 E8 EB 0C 00 00 E8 F6 FF FF FF E8 F2 FF FF FF 83 C4 08 74 04 75 02 EB 02 EB 01 81 50 E8 02 00
ep_only = true
; format = pe

[DIE MSLRH [protector_MSLRH.2]]
; src=DIE protector_MSLRH.2 (protector)
signature = E9 A6 00 00 00 B0 7B 40 00 78 60 40 00 7C 60 40 00 00 00 00 00 B0 3F 00 00 12 62 40 00 4E 65 6F 4C 69 74 65 20 45 78 65 63 75 74 61 62 6C 65 20 46 69 6C 65 20 43 6F 6D 70 72 65 73 73 6F 72 5C 72 5C 6E 43 6F 70 79 72 69 67 68 74 20 28 63 29 20 31 39 39 38 2C 31
ep_only = true
; format = pe

[DIE MSLRH [protector_MSLRH.2]]
; src=DIE protector_MSLRH.2 (protector)
signature = 60 E8 2B 00 00 00 5C 72 5C 6E 5C 72 5C 6E 5C 72 5C 6E 52 65 67 69 73 74 41 72 65 64 20 74 6F 3A 20 4E 4F 4E 2D 43 4F 4D 4D 45 52 43 49 41 4C 21 21 5C 72 5C 6E 5C 72 5C 6E 5C 72 00 58 61 EB 05 E8 EB 04 40 00 EB FA E8 0A 00 00 00 E8 EB 0C 00 00 E8 F6 FF FF FF E8 F2 FF FF FF 83 C4 08 74 04
ep_only = true
; format = pe

[DIE MSLRH [protector_MSLRH.2]]
; src=DIE protector_MSLRH.2 (protector)
signature = B8 ?? ?? ?? ?? 6A 00 68 ?? ?? ?? ?? 64 FF 35 00 00 00 00 64 89 25 00 00 00 00 66 9C 60 50 83 C4 04 61 66 9D 64 8F 05 00 00 00 00 83 C4 08 EB 05 E8 EB 04 40 00 EB FA E8 0A 00 00 00 E8 EB 0C 00 00 E8 F6 FF FF FF E8 F2 FF FF FF 83 C4 08 74 04 75 02 EB 02 EB
ep_only = true
; format = pe

[DIE MSLRH [protector_MSLRH.2]]
; src=DIE protector_MSLRH.2 (protector)
signature = 53 55 8B E8 33 DB EB E8 00 00 00 00 58 2D ?? ?? ?? ?? 50 60 33 C9 50 58 50 50 8B E8 51 FD 2E 2B 84 ?? ?? ?? ?? ?? 8B F0 2E 03 B4 ?? ?? ?? ?? ?? 8B F8
ep_only = true
; format = pe

[DIE MSLRH [protector_MSLRH.2]]
; src=DIE protector_MSLRH.2 (protector)
signature = 55 8B EC 56 57 BF ?? ?? ?? ?? 8B 75 ?? 85 F6 5F 5E 5D EB EB EB E8 E8 EB 83 C4
ep_only = true
; format = pe

[DIE MZ-Crypt [protector_MZ-Crypt.2]]
; src=DIE protector_MZ-Crypt.2 (protector)
signature = 60 E8 00 00 00 00 5D 81 ED 25 14 40 00 8B BD 77 14 40 00 8B 8D 7F 14 40 00 EB 28 83 7F 1C 07 75 1E 8B 77 0C 03 B5 7B 14
ep_only = true
; format = pe

[DIE MZ0oPE [protector_MZ0oPE.2]]
; src=DIE protector_MZ0oPE.2 (protector)
signature = EB CA 89 03 83 C3 04 87 FE 32 C0 AE 75 FD 87 FE 80 3E FF 75 E2 46 5B 83 C3 04 53 8B 1B 80 3F FF 75 C9 8B E5 61 68
ep_only = true
; format = pe

[DIE Metrowerks CodeWarrior [protector_Metrowerks_CodeWarrior.2]]
; src=DIE protector_Metrowerks_CodeWarrior.2 (protector)
signature = 55 89 E5 53 56 57 8B 75 0C 8B 5D 10 83 FE 01 74 05 83 FE 02 75 12 53 56 FF 75 08 E8 6E FF FF FF 09 C0 75 04 31 C0 EB 21 53 56 FF 75 08 E8
ep_only = true
; format = pe

[DIE Metrowerks CodeWarrior [protector_Metrowerks_CodeWarrior.2]]
; src=DIE protector_Metrowerks_CodeWarrior.2 (protector)
signature = 55 89 E5 53 56 83 EC 44 55 B8 FF FF FF FF 50 50 68 ?? ?? ?? ?? 64 FF 35 00 00 00 00 64 89 25 00 00 00 00 68
ep_only = true
; format = pe

[DIE Metrowerks CodeWarrior.2.sg [Metrowerks CodeWarrior.2]]
; src=DIE Metrowerks CodeWarrior.2 ()
signature = 55 89 E5 55 B8 FF FF FF FF 50 50 68 ?? ?? ?? ?? 64 FF 35 00 00 00 00 64 89 25 00 00 00 00 68
ep_only = true
; format = pe

[DIE MiKTeX Installer [installer_Miktex_Installer.1]]
; src=DIE installer_Miktex_Installer.1 (installer)
signature = E9 48 83 EC ?? E8 E9 48 89 5C 24 ?? 55 48 8B EC 48 83 EC ?? 48 8B 05 ?? ?? ?? ?? 48 BB ?? ?? ?? ?? ?? ?? ?? ?? 48 3B C3 75 ?? 48 83 65
ep_only = true
; format = pe

[DIE MicroJoiner [joiner_MicroJoiner.1]]
; src=DIE joiner_MicroJoiner.1 (joiner)
signature = BF ?? ?? ?? ?? 83 EC 30 8B EC E8 C8 FF FF FF E8 C3 FF FF FF
ep_only = true
; format = pe

[DIE MicroJoiner [joiner_MicroJoiner.1]]
; src=DIE joiner_MicroJoiner.1 (joiner)
signature = BF ?? ?? ?? ?? 8D 5F 21 6A 0A 58 6A 04 59 60 57 E8 8E 00 00 00
ep_only = true
; format = pe

[DIE Microsoft Cabinet [sfx_Cab.1]]
; src=DIE sfx_Cab.1 (sfx)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 57 FF 15 ?? ?? ?? ?? A3 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? A1 ?? ?? ?? ?? 66 25 ?? ?? 3D
ep_only = true
; format = pe

[DIE Microsoft Cabinet [sfx_Cab.1]]
; src=DIE sfx_Cab.1 (sfx)
signature = 6A ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 66 81 3D ?? ?? ?? ?? ?? ?? 75 ?? A1 ?? ?? ?? ?? 81 B8 ?? ?? ?? ?? ?? ?? ?? ?? 75
ep_only = true
; format = pe

[DIE Microsoft Cabinet [sfx_Cab.1]]
; src=DIE sfx_Cab.1 (sfx)
signature = E9 55 8B EC 81 EC ?? ?? ?? ?? 83 0D ?? ?? ?? ?? ?? 53 56 57 6A ?? 33 DB BF ?? ?? ?? ?? 68 ?? ?? ?? ?? 89 5D ?? 88 1D
ep_only = true
; format = pe

[DIE Microsoft Compound-based installer (MSI) [installer_Microsoft_Compound-based_installer.1]]
; src=DIE installer_Microsoft_Compound-based_installer.1 (installer)
signature = 55 8B EC B9 ?? ?? ?? ?? 6A ?? 6A ?? 49 75 ?? 51 53 56 57 B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 33 C0 55 68
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 7D ?? ?? 75 ?? E8 ?? ?? ?? ?? FF 75 ?? 8B 4D ?? 8B 55 ?? E8
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 EC ?? 53 8B 5D ?? 83 FB ?? 75 ?? 56 57 E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? BB ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 7D ?? ?? 0F 84 ?? ?? ?? ?? FF 75 ?? FF 75 ?? E8 ?? ?? ?? ?? 59 59 5D
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 83 7C 24 ?? ?? 8B 44 24 ?? A3 ?? ?? ?? ?? 75 ?? 68 ?? ?? ?? ?? 6A
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 8B 45 ?? 83 F8 ?? 75 ?? 68 ?? ?? ?? ?? FF 15
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC E8 8B FF 55 8B EC 83 EC ?? C7 45 ?? ?? ?? ?? ?? C7 45 ?? ?? ?? ?? ?? 81 3D
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 EC ?? 83 7D ?? ?? 75 ?? 56 57 E8 ?? ?? ?? ?? B8 ?? ?? ?? ?? BE ?? ?? ?? ?? 8B F8
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC E8 ?? ?? ?? ?? 5D E9
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 7D ?? ?? 75 ?? E8 ?? ?? ?? ?? 8B 45 ?? 50 8B 4D ?? 51 8B 55 ?? 52 E8
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? BB ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 57 BF ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 7D ?? ?? 75 ?? E8 ?? ?? ?? ?? 5D E9 ?? ?? ?? ?? 8B FF 55
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 64 89 25 00 00 00 00 83 EC ?? 53 56 57 89 65
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 53 8B 5D ?? 56 8B 75 ?? 85 F6 57 8B 7D
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 53 8B 5D ?? 56 8B 75 ?? 57 8B 7D ?? 85 F6 75
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B 44 24 ?? 83 E8 ?? 74 ?? 48 75 ?? 8B 44 24 ?? 50 A3 ?? ?? ?? ?? FF 15
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 8B 45 ?? 83 F8 ?? 56 57 0F 84 ?? ?? ?? ?? 33 FF 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 51 8B 45 ?? 89 45 ?? 83 7D ?? ?? 74 ?? 83 7D
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 56 8B 75 ?? 83 FE ?? 74 ?? 83 FE ?? 75 ?? A1
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 6A ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? BF ?? ?? ?? ?? 8B C7 E8 ?? ?? ?? ?? 89 65 ?? 8B F4 89 3E 56 FF
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 6A ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 66 81 3D ?? ?? ?? ?? ?? ?? 75 ?? A1
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 6A ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 40 89 45 ?? 8B 75 ?? 33 FF
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 53 8B 5D ?? 56 8B 75 ?? 85 F6 57 8B 7D
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = FF F5 89 E5 66 F7 C6 ?? ?? 80 C3 ?? 80 EB ?? 81 EC ?? ?? ?? ?? 66 C1 EB ?? 66 89 ED
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 66 89 FF 55 89 E5 81 EC ?? ?? ?? ?? 81 4D ?? ?? ?? ?? ?? 0F 82 ?? ?? ?? ?? 53 8D 45
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 7D ?? ?? 75 ?? E8 ?? ?? ?? ?? 5D E9
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 8B 45 ?? 83 E8 ?? 56 6A ?? 5E 0F 84
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 8B 45 ?? 56 33 F6 46 85 C0
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC A1 ?? ?? ?? ?? 85 C0 B9 ?? ?? ?? ?? 74 ?? 3B C1 75 ?? A1
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 EC ?? 53 56 8B 75 ?? 8B 46 ?? 57 33 FF 89 7D
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = E8 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 85 C0 74 ?? 3D ?? ?? ?? ?? 75 ?? 56 8D
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 53 55 56 8B 74 ?? ?? 85 F6 57 B8 ?? ?? ?? ?? 75 ?? 8B 0D
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 64 89 25 00 00 00 00 83 C4 ?? 53 56 57
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 53 56 57 BB ?? ?? ?? ?? 8B 7C ?? ?? 55 3B FB 74 ?? 85 FF
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 83 7D ?? ?? 0F 84 ?? ?? ?? ?? FF 75 ?? FF 75 ?? FF 75 ?? E8 ?? ?? ?? ?? 83 C4
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 7D ?? ?? 74 ?? 8B 55 ?? 51 E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 33 C5 89 45 ?? 56 33 F6 57
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 83 7D ?? ?? 75 ?? E8 55 8B EC 83 EC ?? 83 65 ?? ?? 83 65 ?? ?? A1 ?? ?? ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 33 C5 89 45 ?? 56 8B 75 ?? 57 83 FE
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 83 7D ?? ?? 75 ?? E8 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? 3B C7 BB
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 83 7D ?? ?? 75 ?? E8 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 7D ?? ?? 75 ?? E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 57 BF ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B 44 24 ?? 83 E8 ?? 74 ?? 48 75 ?? 56 8B 74 24 ?? 56 FF 15
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 83 7C 24 ?? ?? 75 ?? E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 85 C0
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 56 E8 ?? ?? ?? ?? 85 C0 7C ?? E8 E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 57 BF ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC E8 55 8B EC 83 EC ?? C7 45 ?? ?? ?? ?? ?? C7 45 ?? ?? ?? ?? ?? 81 3D
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 8B 45 ?? 89 ?? ?? ?? ?? ?? 83 ?? ?? ?? ?? ?? ?? 0F 84 ?? ?? ?? ?? 83
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 51 C7 45 ?? ?? ?? ?? ?? 83 7D ?? ?? 75 ?? 83 3D ?? ?? ?? ?? ?? 75 ?? 33 C0 E9
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 83 EC ?? 83 65 ?? ?? 53 56 57 8B 3D ?? ?? ?? ?? 6A ?? 59 33 C0
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 83 EC ?? 53 56 57 8B 3D ?? ?? ?? ?? 8D 45 ?? 33 DB
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 83 7D ?? ?? 75 ?? 8D 85 ?? ?? ?? ?? C7 85
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B 44 24 ?? 53 83 F8 ?? 56 74 ?? 33 C9 3B C1 0F 84 ?? ?? ?? ?? 83 F8 ?? 0F 84 ?? ?? ?? ?? 6A ?? 58 5E 5B
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 83 7C 24 ?? ?? 8B 44 24 ?? A3 ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? 75 ?? E8 ?? ?? ?? ?? B8 ?? ?? ?? ?? C2
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 7D ?? ?? 75 ?? E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? BB ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 7D ?? ?? 0F 84 ?? ?? ?? ?? FF 75 ?? 8B 4D ?? 8B 55 ?? E8 ?? ?? ?? ?? 59 5D
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 83 7C 24 ?? ?? 0F 84 E8 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 83 7C 24 ?? ?? 75 ?? E8 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = E8 55 8B EC 83 EC ?? 83 65 ?? ?? 83 65 ?? ?? A1 ?? ?? ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 8B FF 55 8B EC 83 7D ?? ?? 75 ?? E8 8B FF 55 8B EC 83 EC ?? 83 65 ?? ?? 83 65 ?? ?? A1 ?? ?? ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = E8 8B FF 55 8B EC 83 EC ?? 83 65 ?? ?? 83 65 ?? ?? A1 ?? ?? ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B C7
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = E8 8B 0D ?? ?? ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B CF 74 ?? 85 CE 75 ?? E8
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 53 55 56 8B 74 24 ?? 85 F6 57 B8 ?? ?? ?? ?? 74 ?? 8B 7C 24 ?? 8B 5C 24 ?? 83 FE ?? 74
ep_only = true
; format = pe

[DIE Microsoft Visual C/C++ [compiler_EP.MSVC.4]]
; src=DIE compiler_EP.MSVC.4 (compiler)
signature = 53 56 57 BB ?? ?? ?? ?? 8B 7C 24 ?? 55 3B FB 0F 85 ?? ?? ?? ?? 01 1D
ep_only = true
; format = pe

[DIE MinGW [compiler_MinGW.6]]
; src=DIE compiler_MinGW.6 (compiler)
signature = 55 89 E5 83 EC ?? E8 55 89 E5 83 EC ?? 53 83 C4 ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 83 C4 ?? E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 83 C4
ep_only = true
; format = pe

[DIE MinGW.4.sg [MinGW.4]]
; src=DIE MinGW.4 ()
signature = 55 89 E5 83 EC 08 C7 04 24 01 00 00 00 FF 15 ?? ?? ?? ?? E8 C8 FE FF FF 90 8D B4 26 00 00 00 00 55 89 E5 83 EC 08 C7 04 24 02 00 00 00 FF 15
ep_only = true
; format = pe

[DIE MinGW.4.sg [MinGW.4]]
; src=DIE MinGW.4 ()
signature = 55 89 E5 83 EC 08 83 C4 F4 6A ?? A1 ?? ?? ?? ?? FF D0 E8 ?? FF FF FF
ep_only = true
; format = pe

[DIE MinGW.4.sg [MinGW.4]]
; src=DIE MinGW.4 ()
signature = 55 89 E5 83 EC 14 6A ?? FF 15 ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 00 00 00 00
ep_only = true
; format = pe

[DIE Minke [protector_Minke.2]]
; src=DIE protector_Minke.2 (protector)
signature = 55 8B EC 83 C4 F0 53 ?? ?? ?? ?? ?? 10 E8 7A F6 FF FF BE ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 E8 FA F8 FF FF BA
ep_only = true
; format = pe

[DIE Mioplanet installer [installer_Mioplanet_installer.1]]
; src=DIE installer_Mioplanet_installer.1 (installer)
signature = EB A1 ?? ?? ?? ?? C1 E0 ?? A3 ?? ?? ?? ?? 52 6A ?? E8 ?? ?? ?? ?? 8B D0 E8 ?? ?? ?? ?? 5A E8
ep_only = true
; format = pe

[DIE MoleBox Ultra [protector_MoleBox_Ultra.2]]
; src=DIE protector_MoleBox_Ultra.2 (protector)
signature = 55 89 E5 E8 ?? ?? ?? ?? 5D C3 CC
ep_only = true
; format = pe

[DIE MoleBox [packer_MoleBox.2]]
; src=DIE packer_MoleBox.2 (packer)
signature = E8 00 00 00 00 60 E8 E8 E8 55 8B EC 83 EC ?? 56 57 6A ?? FF 15 ?? ?? ?? ?? 89 45 ?? 68 ?? ?? ?? ?? 6A ?? FF 15
ep_only = true
; format = pe

[DIE MoleBox [packer_MoleBox.2]]
; src=DIE packer_MoleBox.2 (packer)
signature = E8 00 00 00 00 60 E8 E8 8B 44 24 ?? 50 8B 44 24 ?? 50 E8 55 8B EC 83 EC ?? 53 56 57 6A ?? FF 15
ep_only = true
; format = pe

[DIE MoleBox [packer_MoleBox.2]]
; src=DIE packer_MoleBox.2 (packer)
signature = 60 E8 E8 E8 55 8B EC 83 EC ?? 56 57 6A ?? FF 15 ?? ?? ?? ?? 89 45 ?? 68 ?? ?? ?? ?? 6A ?? FF 15
ep_only = true
; format = pe

[DIE MoleBox [packer_MoleBox.2]]
; src=DIE packer_MoleBox.2 (packer)
signature = EB B8 ?? ?? ?? ?? 83 38 ?? 74 ?? 50 FF 70 ?? FF 30 50 83 04 24 ?? E8 55 8B EC A1 ?? ?? ?? ?? 53 56 8B 75 ?? 85 C0 57 8B DE 75 ?? 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? FF 15
ep_only = true
; format = pe

[DIE MoleBox.2.sg [MoleBox.2]]
; src=DIE MoleBox.2 ()
signature = 6A 28 68 ?? ?? ?? ?? E8 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 8B 44 24 10 89 6C 24 10 8D 6C 24 10 2B E0 53 56 57 8B 45 F8 89 65 E8
ep_only = true
; format = pe

[DIE MoleBox.2.sg [MoleBox.2]]
; src=DIE MoleBox.2 ()
signature = 55 89 E5 83 EC 08 C7 04 24 01 00 00 00 FF 15 ?? ?? ?? ?? E8 B8 FE FF FF 90 8D B4 26 00 00 00 00 55 89 E5 83 EC 08 C7 04 24 02 00 00 00 FF 15
ep_only = true
; format = pe

[DIE Morphine [protector_Morphine.2]]
; src=DIE protector_Morphine.2 (protector)
signature = FF 25 ?? ?? ?? ?? 8B C0 FF 25 ?? ?? ?? ?? 8B C0
ep_only = true
; format = pe

[DIE Morphnah [protector_Morphnah.2]]
; src=DIE protector_Morphnah.2 (protector)
signature = 55 8B EC 87 E5 5D E9 55 8B EC 83 EC ?? 53 56 57 60 64 A1 ?? ?? ?? ?? 8B 40 ?? 89 45 ?? 64 A1 ?? ?? ?? ?? C7 40
ep_only = true
; format = pe

[DIE Morphnah [protector_Morphnah.2]]
; src=DIE protector_Morphnah.2 (protector)
signature = 60 E8 5D 81 ED ?? ?? ?? ?? 8B BD ?? ?? ?? ?? 8B 8D ?? ?? ?? ?? B8 ?? ?? ?? ?? 01 E8 80 30 ?? 83 F9 ?? 74 ?? 81 7F ?? ?? ?? ?? ?? 75 ?? 8B 57
ep_only = true
; format = pe

[DIE Morphnah [protector_Morphnah.2]]
; src=DIE protector_Morphnah.2 (protector)
signature = 60 E8 5D 81 ED ?? ?? ?? ?? 31 C0 40 83 F0 ?? 40 3D ?? ?? ?? ?? 75 ?? BE ?? ?? ?? ?? EB ?? EB ?? 8B 85 ?? ?? ?? ?? 83 F8 ?? 75 ?? 31 C0 01 EE 3D
ep_only = true
; format = pe

[DIE Morphnah [protector_Morphnah.2]]
; src=DIE protector_Morphnah.2 (protector)
signature = EB 60 8B 4C ?? ?? 87 D1 87 D1 8B 09 3B ED
ep_only = true
; format = pe

[DIE Myriad Install [installer_Myriad_Install.1]]
; src=DIE installer_Myriad_Install.1 (installer)
signature = 55 89 E5 53 56 83 EC ?? 55 B8 ?? ?? ?? ?? 50 50 68 ?? ?? ?? ?? 64 FF 35 ?? ?? ?? ?? 64 89 25 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE Mystic Compressor [packer_Mystic_Compressor.2]]
; src=DIE packer_Mystic_Compressor.2 (packer)
signature = 55 8B EC 83 EC ?? 6A ?? FF 35 ?? ?? ?? ?? 6A ?? FF 15 ?? ?? ?? ?? 8D 55 ?? 52 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 6A ?? FF 35
ep_only = true
; format = pe

[DIE Mystic Compressor [packer_Mystic_Compressor.2]]
; src=DIE packer_Mystic_Compressor.2 (packer)
signature = 55 8B EC 83 C4 ?? 68 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 89 45 ?? 68 ?? ?? ?? ?? FF 75 ?? FF 15 ?? ?? ?? ?? 89 45 ?? 8D 55 ?? 52 6A ?? 68
ep_only = true
; format = pe

[DIE N-Code [protector_N-Code.2]]
; src=DIE protector_N-Code.2 (protector)
signature = 90 66 BE ?? ?? 66 83 FE ?? 74 ?? 66 B8 ?? ?? 66 BE ?? ?? 66 83 FE ?? 74 ?? 66 83 E8 ?? 66 BB ?? ?? 66 83 C3 ?? 66 43 66 81 FB ?? ?? 74 ?? 66 83 F8
ep_only = true
; format = pe

[DIE N-Joiner [joiner_N-Joiner.1]]
; src=DIE joiner_N-Joiner.1 (joiner)
signature = 6A 00 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 6A 00 E8 14 00 00 00 6A 00 E8 13 00 00 00 CC FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25
ep_only = true
; format = pe

[DIE N-Joy [protector_N-Joy.2]]
; src=DIE protector_N-Joy.2 (protector)
signature = 55 8B EC 83 C4 F0 B8 ?? ?? ?? ?? E8 ?? ?? FF FF 6A 00 68 ?? ?? ?? ?? 6A 0A 6A 00 E8 ?? ?? FF FF E8 ?? ?? FF FF 8D 40 00
ep_only = true
; format = pe

[DIE NFD parity (N-Z) [protector_NFD_parity_N-Z.8]]
; src=DIE protector_NFD_parity_N-Z.8 (protector)
signature = 48 81 EC C0 00 00 00 48 83 C4 40 48 89 04 24 48 89 4C 24 08 48 89 54 24 10 48 89 5C 24 18 48 89 6C 24 20 48 89 74 24 28 48 89 7C 24 30 4C 89 44 24 38 4C 89 4C 24 40 4C 89 54 24 48 4C 89 5C 24 50 4C 89 64 24 58 4C 89 6C 24 60 4C 89 74 24 68 4C 89 7C 24 70 48 83 EC 40 E8 00 00 00 00 5D
ep_only = true
; format = pe

[DIE NFD parity (N-Z) [protector_NFD_parity_N-Z.8]]
; src=DIE protector_NFD_parity_N-Z.8 (protector)
signature = 9C 60 E8 00 00 00 00 5D
ep_only = true
; format = pe

[DIE NFD parity (N-Z) [protector_NFD_parity_N-Z.8]]
; src=DIE protector_NFD_parity_N-Z.8 (protector)
signature = 83 3D ?? ?? ?? ?? 00 75 05 E9 ?? ?? ?? ?? C3
ep_only = true
; format = pe

[DIE NFD parity (N-Z) [protector_NFD_parity_N-Z.8]]
; src=DIE protector_NFD_parity_N-Z.8 (protector)
signature = 83 EC 04 50 53 E8 01 00 00 00 CC 58 8B D8 40
ep_only = true
; format = pe

[DIE NFO [protector_NFO.2]]
; src=DIE protector_NFO.2 (protector)
signature = 60 9C 8D 50 ?? 2B C9 B1 ?? 8A 02 34 D1 88 02 42 E2
ep_only = true
; format = pe

[DIE NOS Installer [installer_NOS_Installer.1]]
; src=DIE installer_NOS_Installer.1 (installer)
signature = 50 E8 00 00 00 00 5B 81 EB ?? ?? ?? ?? B9 ?? ?? ?? ?? 2B D9 8B F3 81 EB ?? ?? ?? ?? 8B FB 81 EB ?? ?? ?? ?? 57 51 56 E8 ?? ?? ?? ?? 83 C4 ?? 8B AB ?? ?? ?? ?? 8D 2C 2B 4D 8A 4D ?? 80 F9 ?? 74 ?? 83 ED ?? 8B D3 2B 53
ep_only = true
; format = pe

[DIE NOS Installer [installer_NOS_Installer.1]]
; src=DIE installer_NOS_Installer.1 (installer)
signature = E8 58 BB ?? ?? ?? ?? 8B B3 ?? ?? ?? ?? 8D 04 33 48 8A 08 80 F9 ?? 74 ?? 83 E8 ?? 8B 10 8B B3 ?? ?? ?? ?? 03 F3 8D BB ?? ?? ?? ?? 57 8B CA 2B CE 51 56
ep_only = true
; format = pe

[DIE NTPacker [packer_NTPacker.2]]
; src=DIE packer_NTPacker.2 (packer)
signature = 55 8B EC 83 C4 E0 53 33 C0 89 45 E0 89 45 E4 89 45 E8 89 45 EC B8 ?? ?? ?? ?? E8 ?? ?? FF FF 33 C0 55 68
ep_only = true
; format = pe

[DIE NTSHELL [packer_NTShell.2]]
; src=DIE packer_NTShell.2 (packer)
signature = 55 E8 ?? ?? ?? ?? 5D 81 ED ?? ?? ?? ?? EB EB 8D 85 ?? ?? ?? ?? 8D BD ?? ?? ?? ?? EB 8D B5 ?? ?? ?? ?? EB 8B CF EB 2B C8 4F FD EB 33 DB EB 8A 07 EB D2 C8 EB 2A ?? ?? EB E8
ep_only = true
; format = pe

[DIE NakedPacker [packer_NakedPacker.2]]
; src=DIE packer_NakedPacker.2 (packer)
signature = 60 FC 0F B6 05 ?? ?? ?? ?? ?? ?? 75 31 B8 ?? ?? ?? ?? 2B 05 ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 05 ?? ?? ?? ?? A3 ?? ?? ?? ?? E8 9A 00 00 00 A3
ep_only = true
; format = pe

[DIE NanoZip [sfx_NanoZip.1]]
; src=DIE sfx_NanoZip.1 (sfx)
signature = 60 BE ?? ?? ?? ?? 8D BE ?? ?? ?? ?? 57 89 E5 8D 9C 24 ?? ?? ?? ?? 31 C0 50 39 DC 75
ep_only = true
; format = pe

[DIE Native UD Packer [packer_Native_UD_Packer.2]]
; src=DIE packer_Native_UD_Packer.2 (packer)
signature = 31 C0 31 DB 31 C9 EB 0E 6A 00 6A 00 6A 00 6A 00 FF 15 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 89 C7 68
ep_only = true
; format = pe

[DIE NeoLite [packer_NeoLite.2]]
; src=DIE packer_NeoLite.2 (packer)
signature = E9 8B 44 ?? ?? 23 05 ?? ?? ?? ?? E8 53 51 52 56 57 C8 ?? ?? ?? 50 81 ED ?? ?? ?? ?? 8D ?? ?? ?? ?? ?? B8 ?? ?? ?? ?? 8B 1D
ep_only = true
; format = pe

[DIE NeoLite [packer_NeoLite.2]]
; src=DIE packer_NeoLite.2 (packer)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 4E 65 6F 4C 69 74 65
ep_only = true
; format = pe

[DIE NeoLite [packer_NeoLite.2]]
; src=DIE packer_NeoLite.2 (packer)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 4E 65 6F 4C 69 74 65
ep_only = true
; format = pe

[DIE NeoLite [packer_NeoLite.2]]
; src=DIE packer_NeoLite.2 (packer)
signature = E9 8B 44 24 ?? 8D 54 24 ?? 2E 23 05 ?? ?? ?? ?? E8 ?? ?? ?? ?? 09 C0 74 ?? 2E FF 35
ep_only = true
; format = pe

[DIE NeoLite [packer_NeoLite.2]]
; src=DIE packer_NeoLite.2 (packer)
signature = E9 E9 8B 44 24 ?? 8D 54 24 ?? 2E 23 05 ?? ?? ?? ?? E8 ?? ?? ?? ?? 09 C0 74 ?? 2E FF 35
ep_only = true
; format = pe

[DIE NeoLite [packer_NeoLite.2]]
; src=DIE packer_NeoLite.2 (packer)
signature = E9 E9 8B 44 24 ?? 8D 54 24 ?? 23 05 ?? ?? ?? ?? E8 ?? ?? ?? ?? FF 35 ?? ?? ?? ?? 50 FF 25
ep_only = true
; format = pe

[DIE NeoLite [packer_NeoLite.2]]
; src=DIE packer_NeoLite.2 (packer)
signature = E9 8B 44 24 ?? 8D 54 24 ?? 23 05 ?? ?? ?? ?? E8 ?? ?? ?? ?? FF 35 ?? ?? ?? ?? 50 FF 25
ep_only = true
; format = pe

[DIE NeoLite [packer_NeoLite.2]]
; src=DIE packer_NeoLite.2 (packer)
signature = E9 8B 44 24 ?? 23 05 ?? ?? ?? ?? E8 ?? ?? ?? ?? FE 05 ?? ?? ?? ?? FF E0
ep_only = true
; format = pe

[DIE Ningishzida [protector_Ningishzida.2]]
; src=DIE protector_Ningishzida.2 (protector)
signature = 9C 60 96 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? B9 04 1B 00 00 8D BD ?? ?? ?? ?? 8B F7 AC
ep_only = true
; format = pe

[DIE North Star PE Shrinker [protector_North_Star_PE_Shrinker.2]]
; src=DIE protector_North_Star_PE_Shrinker.2 (protector)
signature = 9C 60 E8 00 00 00 00 5D B8 ?? ?? ?? ?? 2D ?? ?? ?? ?? 2B E8 8D B5
ep_only = true
; format = pe

[DIE NsPack [packer_NsPack.2]]
; src=DIE packer_NsPack.2 (packer)
signature = 9C 60 E8 ?? ?? ?? ?? ?? 83 ?? ?? 8D 8D ?? ?? ?? ?? 80 39 ?? 0F ?? ?? ?? ?? ?? C6 01 ?? 8B C5
ep_only = true
; format = pe

[DIE NsPack [packer_NsPack.2]]
; src=DIE packer_NsPack.2 (packer)
signature = 9C 60 E8 ?? ?? ?? ?? 5D 83 ED ?? 8D 9D ?? ?? ?? ?? 8A 03 3C ?? 74 ?? 8D 9D ?? ?? ?? ?? 8A 03
ep_only = true
; format = pe

[DIE NsPack [packer_NsPack.2]]
; src=DIE packer_NsPack.2 (packer)
signature = 9C 60 E8 ?? ?? ?? ?? 5D 83 ED ?? 8D 85 ?? ?? ?? ?? 83 38 ?? 0F ?? ?? ?? ?? ?? C7 00 ?? ?? ?? ?? 8B D5
ep_only = true
; format = pe

[DIE NsPack [packer_NsPack.2]]
; src=DIE packer_NsPack.2 (packer)
signature = 9C 60 E8 ?? ?? ?? ?? 5D 83 ED ?? 8D 85 ?? ?? ?? ?? 80 38 ?? 0F ?? ?? ?? ?? ?? C6 00 ?? 8B D5
ep_only = true
; format = pe

[DIE NsPack [packer_NsPack.2]]
; src=DIE packer_NsPack.2 (packer)
signature = 9C 60 E8 ?? ?? ?? ?? 5D B8 ?? ?? ?? ?? 2B E8 8D B5 ?? ?? ?? ?? 8A 06 3C ?? 74 ?? 8B F5
ep_only = true
; format = pe

[DIE NsPack [packer_NsPack.2]]
; src=DIE packer_NsPack.2 (packer)
signature = E9 E9 E9 9C 60 E8 ?? ?? ?? ?? 5D B8 ?? ?? ?? ?? 2B E8 8D B5 ?? ?? ?? ?? 8B 06
ep_only = true
; format = pe

[DIE NsPack [packer_NsPack.2]]
; src=DIE packer_NsPack.2 (packer)
signature = 9C 60 E8 ?? ?? ?? ?? 5D 83 ED ?? 8D 85 ?? ?? ?? ?? 80 38 ?? 74 ?? 8D 85 ?? ?? ?? ?? 80 38 ?? 0F 84 ?? ?? ?? ?? C6 00 ?? 8B D5
ep_only = true
; format = pe

[DIE Nullsoft Scriptable Install System [installer_Nullsoft_Scriptable_Install_System.1]]
; src=DIE installer_Nullsoft_Scriptable_Install_System.1 (installer)
signature = 55 8B EC 83 EC 2C 53 56 33 F6 57 56 89 75 DC 89 75 F4 BB A4 9E 40 00 FF 15 60 70 40 00 BF C0 B2 40 00
ep_only = true
; format = pe

[DIE Nullsoft Scriptable Install System [installer_Nullsoft_Scriptable_Install_System.1]]
; src=DIE installer_Nullsoft_Scriptable_Install_System.1 (installer)
signature = 83 EC 5C 53 55 56 57 FF 15
ep_only = true
; format = pe

[DIE Nullsoft Scriptable Install System [installer_Nullsoft_Scriptable_Install_System.1]]
; src=DIE installer_Nullsoft_Scriptable_Install_System.1 (installer)
signature = 83 EC 0C 53 56 57 FF 15 ?? ?? 40 00 05
ep_only = true
; format = pe

[DIE Nullsoft Scriptable Install System [installer_Nullsoft_Scriptable_Install_System.1]]
; src=DIE installer_Nullsoft_Scriptable_Install_System.1 (installer)
signature = 83 EC 0C 53 55 56 57 FF 15 ?? 70 40 00 8B 35 ?? 92 40 00 05 E8 03 00 00 89 44 24 14 B3 20 FF 15 2C 70 40 00
ep_only = true
; format = pe

[DIE Nullsoft Scriptable Install System [installer_Nullsoft_Scriptable_Install_System.1]]
; src=DIE installer_Nullsoft_Scriptable_Install_System.1 (installer)
signature = 83 EC 14 83 64 24 04 00 53 55 56 57 C6 44 24 13 20 FF 15 30 70 40 00 BE 00 20 7A 00
ep_only = true
; format = pe

[DIE Nullsoft Scriptable Install System [installer_Nullsoft_Scriptable_Install_System.1]]
; src=DIE installer_Nullsoft_Scriptable_Install_System.1 (installer)
signature = 83 EC 10 53 55 56 57 C7 44 24 14 ?? ?? 40 00 33 ED C6 44 24 13 20 FF 15 2C 70 40 00
ep_only = true
; format = pe

[DIE Nullsoft Scriptable Install System [installer_Nullsoft_Scriptable_Install_System.1]]
; src=DIE installer_Nullsoft_Scriptable_Install_System.1 (installer)
signature = 83 EC 0C 53 55 56 57 C7 44 24 10 ?? ?? ?? ?? 33 DB C6 44 24 14 20 FF 15 ?? ?? ?? ?? 53 FF 15
ep_only = true
; format = pe

[DIE Nullsoft Scriptable Install System [installer_Nullsoft_Scriptable_Install_System.1]]
; src=DIE installer_Nullsoft_Scriptable_Install_System.1 (installer)
signature = 83 EC 20 53 55 56 33 DB 57 89 5C 24 18 C7 44 24 10 ?? ?? ?? ?? C6 44 24 14 20 FF 15
ep_only = true
; format = pe

[DIE Nullsoft Scriptable Install System [installer_Nullsoft_Scriptable_Install_System.1]]
; src=DIE installer_Nullsoft_Scriptable_Install_System.1 (installer)
signature = 55 8B EC 83 EC ?? 53 56 33 F6 57 56 89 75 ?? 89 75 ?? BB ?? ?? ?? ?? FF 15 ?? ?? ?? ?? BF ?? ?? ?? ?? 68 ?? ?? ?? ?? 57 50 A3 ?? ?? ?? ?? FF 15
ep_only = true
; format = pe

[DIE Nullsoft Scriptable Install System [installer_Nullsoft_Scriptable_Install_System.1]]
; src=DIE installer_Nullsoft_Scriptable_Install_System.1 (installer)
signature = 83 EC 0C 53 56 57 FF 15 ?? ?? 40 00
ep_only = true
; format = pe

[DIE ORiEN [protector_ORiEN.2]]
; src=DIE protector_ORiEN.2 (protector)
signature = E9 5D 01 00 00 CE D1 CE ?? 5C 72 5C 6E 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 5C 72 5C 6E 2D 20 4F 52 69 45 4E 20 65 78 65 63 75 74 61 62 6C 65 20 66 69 6C 65 73 20 70 72 6F 74 65 63 74 69 6F 6E 20 73 79 73 74 65 6D 20 2D 5C 72 5C 6E 2D 2D 2D 2D 2D 2D 20 43 72 65 61 74 65 64 20 62 79 20 41 2E 20 46 69 73 75 6E 2C 20 31 39 39 34 2D 32 30 30 33 20 2D 2D 2D 2D 2D 2D 5C 72 5C 6E 2D 2D 2D 2D 2D 2D 2D 20 57 57 57 3A 20 68 74 74 70 3A 2F 2F 7A 61 6C 65 78 66 2E 6E 61 72 6F 64 2E 72 75 2F 20 2D 2D 2D 2D 2D 2D 2D 5C 72 5C 6E 2D 2D 2D 2D 2D 2D 2D 2D 20 65 2D 6D 61 69 6C 3A 20 7A 61 6C 65 78 66 40 68 6F 74 6D 61 69 6C 2E 72 75 20 2D 2D 2D 2D 2D 2D 2D 2D 2D 5C 72 5C 6E 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D 2D
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? E8 29 00 00 00 EB 02 ?? ?? EB 01 ?? 8B 54 24 0C EB 04
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = E8 0E 00 00 00 33 C0 8B 54 24 0C 83 82 B8 00 00 00 0D C3 64 67 FF 36
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? E8 29 00 00 00 EB 02 ?? ?? EB 01 ?? 8B 54 24 0C EB 02
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? E8 25 00 00 00 EB 04 ?? ?? ?? ?? EB 01 ?? 8B 54 24 0C EB 01
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? E8 26 00 00 00 EB 02 ?? ?? EB 02 ?? ?? 8B 54 24 0C EB 01
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? E8 28 00 00 00 EB 04 ?? ?? ?? ?? EB 01 ?? 8B 54 24 0C EB
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 03 ?? ?? ?? E8 2E 00 00 00 EB 04 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? 8B
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? E8 26 00 00 00 EB 03 ?? ?? ?? EB 01 ?? 8B 54 24 0C EB 04
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? E8 27 00 00 00 EB 02 ?? ?? EB 03 ?? ?? ?? 8B 54 24 0C EB 01
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? E8 2A 00 00 00 EB 03 ?? ?? ?? EB 04 ?? ?? ?? ?? 8B 54
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? E8 29 00 00 00 EB 02 ?? ?? EB 03 ?? ?? ?? 8B 54 24 0C EB 02
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? E8 2B 00 00 00 EB 02 ?? ?? EB 02 ?? ?? 8B 54 24 0C EB 03
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? E8 29 00 00 00 EB 03 ?? ?? ?? EB 03 ?? ?? ?? 8B ?? 24 0C EB
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? E8 29 00 00 00 EB 03 ?? ?? ?? EB 02 ?? ?? 8B 54 24 0C EB 03
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? E8 28 00 00 00 EB 01 ?? ?? ?? ?? ?? ?? ?? 8B 54 24 0C
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? E8 27 00 00 00 EB 03 ?? ?? ?? EB 01 ?? 8B 54 24 0C EB 03
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? E8 2C 00 00 00 EB 04 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? 8B 54 24
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? E8 28 00 00 00 EB 01 ?? EB 01 ?? 8B 54 24 0C EB 04
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? E8 29 00 00 00 EB 03 ?? ?? ?? EB 01 ?? 8B 54 24 0C EB 04
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? E8 2A 00 00 00 EB 04 ?? ?? ?? ?? EB 02 ?? ?? 8B 54 24 0C EB 03
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? E8 26 00 00 00 EB 03 ?? ?? ?? EB 01 ?? 8B 54 24 0C EB 02
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 03 ?? ?? ?? E8 ?? ?? ?? ?? EB 02 ?? ?? EB 04 ?? ?? ?? ?? 8B 54 24 0C
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? 50 EB 04 ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 02 ?? ?? EB 04 ?? ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? 50 EB 04 ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 01 ?? EB 01 ?? 8B 54 24 0C
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 02 ?? ?? EB 01 ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 05 ?? ?? ?? ?? ?? 50 EB 04 ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 02 ?? ?? EB 04 ?? ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 03 ?? ?? ?? 50 EB 02 ?? ?? E8 ?? ?? ?? ?? EB 05 ?? ?? ?? ?? ?? EB 04 ?? ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? EB 02 ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? 50 EB 04 ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 03 ?? ?? ?? EB 03 ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 01 ?? EB 02 ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 05 ?? ?? ?? ?? ?? EB 04 ?? ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 05 ?? ?? ?? ?? ?? 50 EB 02 ?? ?? E8 ?? ?? ?? ?? EB 02 ?? ?? EB 03 ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? 50 EB 04 ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? EB 01 ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 03 ?? ?? ?? 50 EB 04 ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? EB 03 ?? ?? ?? 8B 54 24 0C
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? 50 EB 02 ?? ?? E8 ?? ?? ?? ?? EB 03 ?? ?? ?? EB 02 ?? ?? 8B 54 24 0C
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? 50 EB 05 ?? ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 01 ?? EB 02 ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 01 ?? EB 01 ?? 8B 54 24 0C
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 03 ?? ?? ?? E8 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? EB 01 ?? 8B 54 24 0C
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 03 ?? ?? ?? 50 EB 02 ?? ?? E8 ?? ?? ?? ?? EB 01 ?? EB 03 ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 02 ?? ?? EB 04 ?? ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 03 ?? ?? ?? 50 EB 03 ?? ?? ?? E8 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? EB 01 ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 03 ?? ?? ?? EB 04 ?? ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? EB 03 ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 03 ?? ?? ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 03 ?? ?? ?? EB 02 ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? 50 EB 02 ?? ?? E8 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? EB 01 ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? 50 EB 02 ?? ?? E8 ?? ?? ?? ?? EB 03 ?? ?? ?? EB 05 ?? ?? ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 02 ?? ?? EB 03 ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 05 ?? ?? ?? ?? ?? 50 EB 04 ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? EB 03 ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 03 ?? ?? ?? EB 02 ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 05 ?? ?? ?? ?? ?? 50 EB 02 ?? ?? E8 ?? ?? ?? ?? EB 03 ?? ?? ?? EB 04 ?? ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 02 ?? ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 05 ?? ?? ?? ?? ?? EB 01 ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 03 ?? ?? ?? 50 EB 04 ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? EB 01 ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 03 ?? ?? ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 01 ?? EB 02 ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? 50 EB 05 ?? ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 05 ?? ?? ?? ?? ?? EB 03 ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 03 ?? ?? ?? 50 EB 02 ?? ?? E8 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? EB 02 ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 03 ?? ?? ?? 50 EB 02 ?? ?? E8 ?? ?? ?? ?? EB 03 ?? ?? ?? EB 02 ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? 50 EB 04 ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 01 ?? EB 05 ?? ?? ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 05 ?? ?? ?? ?? ?? 50 EB 01 ?? E8 ?? ?? ?? ?? EB 01 ?? EB 03 ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 05 ?? ?? ?? ?? ?? 50 EB 04 ?? ?? ?? ?? E8 ?? ?? ?? ?? EB 01 ?? EB 02 ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? 50 EB 03 ?? ?? ?? E8 ?? ?? ?? ?? EB 04 ?? ?? ?? ?? EB 03 ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 05 ?? ?? ?? ?? ?? 50 EB 03 ?? ?? ?? E8 ?? ?? ?? ?? EB 01 ?? EB 01 ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 01 ?? 50 EB 03 ?? ?? ?? E8 ?? ?? ?? ?? EB 05 ?? ?? ?? ?? ?? EB 03 ?? ?? ?? 33 C0
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB EB 50 EB E8 EB B8 ?? ?? ?? ?? EB EB 05 ?? ?? ?? ?? EB 75 ?? EB 64 FF 30
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 08 ?? ?? ?? ?? ?? ?? ?? ?? EB 03 ?? ?? ?? 50 EB 02
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB E8 ?? ?? 00 00 EB EB 8B 54 24 0C EB
ep_only = true
; format = pe

[DIE Obsidium [protector_Obsidium.2]]
; src=DIE protector_Obsidium.2 (protector)
signature = EB 04 ?? ?? ?? ?? E8 28 00 00 00 EB 01 ?? ?? ?? ?? ?? ?? ?? 8B 54 24
ep_only = true
; format = pe

[DIE Open Source Code Crypter [cryptor_Open_Source_Code_Crypter.2]]
; src=DIE cryptor_Open_Source_Code_Crypter.2 (cryptor)
signature = 55 8B EC B9 09 00 00 00 6A 00 6A 00 49 75 F9 53 56 57 B8 ?? ?? ?? ?? E8 28 F8 FF FF 33 C0 55 68
ep_only = true
; format = pe

[DIE Oracle Solaris Studio [compiler_Oracle_Solaris_Studio.4]]
; src=DIE compiler_Oracle_Solaris_Studio.4 (compiler)
signature = BC 10 20 ?? E0 03 ?? ?? 13 00 ?? ?? E0 22 ?? ?? A2 03 A0 ?? 13 00 ?? ?? E2 22 ?? ?? 13 00 ?? ?? E2 22 ?? ?? A5 2C 20 ?? A4 04 A0 ?? A4 04 40 12 27 00 ?? ?? E8 04 ?? ?? 80 A5 20
ep_only = true
; format = elf

[DIE Oreans CodeVirtualizer [protector_Oreans_CodeVirtualizer.2]]
; src=DIE protector_Oreans_CodeVirtualizer.2 (protector)
signature = EB E9 E9 56 50 53 E8 58 48 89 C3 48 FF C0 48 2D ?? ?? ?? ?? 48 2D ?? ?? ?? ?? 48 05 ?? ?? ?? ?? 80 3B ?? 75 ?? C6 03 ?? BB ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 53 50 E8
ep_only = true
; format = pe

[DIE OxiJoiner [joiner_OxiJoiner.2]]
; src=DIE joiner_OxiJoiner.2 (joiner)
signature = E8 5C 00 00 00 A3 0B 30 40 00 6A 00 E8 68 00 00 00 A3 13 30 40 00 E8 6A 00 00 00 A3 70 3C 40 00 6A 0A FF 35 0B 30 40 00 6A 00 FF 35 13 30 40 00 E8 EA F4 FF FF 6A 00 E8 13 00 00 00 CC FF 25 7C 20 40 00 FF 25 08 20 40 00 FF 25 0C 20 40 00 FF
ep_only = true
; format = pe

[DIE PACE [protector_PACE.2]]
; src=DIE protector_PACE.2 (protector)
signature = 83 3D ?? ?? ?? ?? ?? 75 ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? E8 56 57 8B 3D ?? ?? ?? ?? 8B C7 E8 ?? ?? ?? ?? 8B F0 85 F6 74 ?? 56 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? FF 15
ep_only = true
; format = pe

[DIE PACE [protector_PACE.2]]
; src=DIE protector_PACE.2 (protector)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 57 8D 45 ?? 6A ?? 50 68 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 85 C0 74 ?? 8B 45 ?? EB ?? 8B 75 ?? 6A ?? 56 FF 15 ?? ?? ?? ?? 85 C0 75 ?? 66 81 3E
ep_only = true
; format = pe

[DIE PC Guard [protector_PC_Guard.2]]
; src=DIE protector_PC_Guard.2 (protector)
signature = FC 55 50 E8 00 00 00 00 5D 60 E8 EB 58 EB 40 EB FF E0
ep_only = true
; format = pe

[DIE PC Guard [protector_PC_Guard.2]]
; src=DIE protector_PC_Guard.2 (protector)
signature = FC 55 50 E8 5D EB 60 E8
ep_only = true
; format = pe

[DIE PCShrink [protector_PCShrink.2]]
; src=DIE protector_PCShrink.2 (protector)
signature = 01 AD ?? ?? ?? ?? FF B5 ?? ?? ?? ?? 6A 40 FF 95
ep_only = true
; format = pe

[DIE PCShrink [protector_PCShrink.2]]
; src=DIE protector_PCShrink.2 (protector)
signature = 9C 60 BD ?? ?? ?? ?? 01 AD ?? ?? ?? ?? FF ?? ?? ?? ?? ?? 6A ?? FF ?? ?? ?? ?? ?? 50 50 2D ?? ?? ?? ?? 89 ?? ?? ?? ?? ?? 5F 8D
ep_only = true
; format = pe

[DIE PE Diminisher [protector_PE_Diminisher.2]]
; src=DIE protector_PE_Diminisher.2 (protector)
signature = 53 51 52 56 57 55 E8 00 00 00 00 5D 8B D5 81 ED ?? ?? ?? ?? 2B 95 ?? ?? ?? ?? 81 EA 0B 00 00 00 89 95 ?? ?? ?? ?? 80 BD
ep_only = true
; format = pe

[DIE PE Diminisher [protector_PE_Diminisher.2]]
; src=DIE protector_PE_Diminisher.2 (protector)
signature = 5D 8B D5 81 ED ?? ?? ?? ?? 2B 95 ?? ?? ?? ?? 81 EA 0B ?? ?? ?? 89 95 ?? ?? ?? ?? 80 BD
ep_only = true
; format = pe

[DIE PE Encrypt [protector_PE_Encrypt.2]]
; src=DIE protector_PE_Encrypt.2 (protector)
signature = 55 8B EC 83 C4 D0 53 56 57 8D 75 FC 8B 44 24 30 25 00 00 FF FF 81 38 4D 5A 90 00 74 07 2D 00 10 00 00 EB F1 89 45 FC
ep_only = true
; format = pe

[DIE PE Intro [protector_PE_Intro.2]]
; src=DIE protector_PE_Intro.2 (protector)
signature = 8B 04 24 9C 60 E8 ?? ?? ?? ?? 5D 81 ED ?? ?? ?? ?? 80 BD ?? ?? ?? ?? ?? 0F 85 48
ep_only = true
; format = pe

[DIE PE Lock Phantasm by Ding Boy [protector_PE_Lock_Phantasm_by_Ding_Boy.2]]
; src=DIE protector_PE_Lock_Phantasm_by_Ding_Boy.2 (protector)
signature = 55 57 56 52 51 53 E8 00 00 00 00 5D 8B D5 81 ED
ep_only = true
; format = pe

[DIE PE Lock Phantasm by Ding Boy [protector_PE_Lock_Phantasm_by_Ding_Boy.2]]
; src=DIE protector_PE_Lock_Phantasm_by_Ding_Boy.2 (protector)
signature = 9C 55 57 56 52 51 53 9C FA E8 00 00 00 00 5D 81 ED
ep_only = true
; format = pe

[DIE PE Ninja [protector_PENinja.2]]
; src=DIE protector_PENinja.2 (protector)
signature = 5D 8B C5 81 ED ?? ?? ?? ?? 2B 85 ?? ?? ?? ?? 2D 71 02 00 00 89 85 ?? ?? ?? ?? 0F B6 B5 ?? ?? ?? ?? 8B FD
ep_only = true
; format = pe

[DIE PE Packer by levanvn [packer_PEPacker_levanvn.2]]
; src=DIE packer_PEPacker_levanvn.2 (packer)
signature = 55 8B EC 81 EC 00 01 00 00 C7 45 F4 00 00 40 00 C7 45 ?? 00 10 00 00 8B 45 F4 03 45 ?? 89 45
ep_only = true
; format = pe

[DIE PE Password by SMT [protector_PE_Password.2]]
; src=DIE protector_PE_Password.2 (protector)
signature = E8 04 ?? ?? ?? 8B EC 5D C3 33 C0 5D 8B FD 81 ED ?? ?? ?? ?? 81 EF ?? ?? ?? ?? 83 EF 05 89 AD ?? ?? ?? ?? 8D 9D ?? ?? ?? ?? 8D B5 ?? ?? ?? ?? 46 80
ep_only = true
; format = pe

[DIE PE Protect [protector_PE_Protect.2]]
; src=DIE protector_PE_Protect.2 (protector)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 5C 72 5C 6E 50 45 2D 50 52 4F 54 45 43 54 20 30 2E 39 20 28 43 29 6F
ep_only = true
; format = pe

[DIE PE Quake [protector_PE_Quake.2]]
; src=DIE protector_PE_Quake.2 (protector)
signature = E8 5D 81 ED ?? ?? ?? ?? 8D 75 ?? 56 FF 55 ?? 8D B5 ?? ?? ?? ?? 56 50 FF 55 ?? 89 85 ?? ?? ?? ?? 6A ?? 68
ep_only = true
; format = pe

[DIE PE Runtime Packer [packer_PE_Runtime_Packer.2]]
; src=DIE packer_PE_Runtime_Packer.2 (packer)
signature = 65 48 8B 04 25 60 00 00 00 48 8B 40 10 48 8D B0 00 10 00 00 B9 ?? ?? ?? ?? B3 ?? 30 1E 48 FF C6 FF C9
ep_only = true
; format = pe

[DIE PE-Armor [packer_PE_Armor.2]]
; src=DIE packer_PE_Armor.2 (packer)
signature = 60 E8 41 01 00 00 2E
ep_only = true
; format = pe

[DIE PE-Armor [protector_PE-Armor.2]]
; src=DIE protector_PE-Armor.2 (protector)
signature = E8 5D 81 ED 05 00 00 00 8D 75 3D 56 FF 55 31 8D B5 86 00 00 00 56 50 FF 55 2D 89 85 93 00 00 00
ep_only = true
; format = pe

[DIE PE-Armor [protector_PE-Armor.2]]
; src=DIE protector_PE-Armor.2 (protector)
signature = 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? E8 58 83 EC ?? 5D E9 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? 8D B5 ?? ?? ?? ?? 55 56
ep_only = true
; format = pe

[DIE PE-PACK [packer_PE-PACK]]
; src=DIE packer_PE-PACK (packer)
signature = 60 E8 00 00 00 00 5D 83 ED ?? 80 BD ?? ?? ?? ?? ?? 0F 84 ?? ?? ?? ?? C6 85 ?? ?? ?? ?? ?? 8B C5 2B ?? ?? ?? ?? ?? 89 ?? ?? ?? ?? ?? 89
ep_only = true
; format = pe

[DIE PE-PACK [packer_PE-PACK]]
; src=DIE packer_PE-PACK (packer)
signature = 74 ?? E9 60 E8 ?? ?? ?? ?? 5D 83 ED ?? 80 ?? ?? ?? ?? ?? ?? 0F 84 ?? ?? ?? ?? C6 85 ?? ?? ?? ?? ?? 8B C5 2B ?? ?? ?? ?? ?? 89
ep_only = true
; format = pe

[DIE PE-SHiELD [protector_PE-Shield.2]]
; src=DIE protector_PE-Shield.2 (protector)
signature = E9 60 E8 5D 83 ED ?? EB 8D B5 ?? ?? ?? ?? BA ?? ?? ?? ?? 8A 3C 16 32 FA 80 ?? ?? 80 ?? ?? 88 ?? ?? 4A EB
ep_only = true
; format = pe

[DIE PE-SHiELD [protector_PE-Shield.2]]
; src=DIE protector_PE-Shield.2 (protector)
signature = 60 E8 5D 83 ED ?? EB 8D ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 8A ?? ?? 32 ?? 80 ?? ?? 80 ?? ?? 88 ?? ?? ?? EB
ep_only = true
; format = pe

[DIE PE-SHiELD [protector_PE-Shield.2]]
; src=DIE protector_PE-Shield.2 (protector)
signature = 60 E8 41 4E 41 4B 49 4E 5D 83 ED ?? EB 8D ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 8A ?? ?? 32
ep_only = true
; format = pe

[DIE PE-SHiELD [protector_PE-Shield.2]]
; src=DIE protector_PE-Shield.2 (protector)
signature = E8 4E 86 ED 38 CA 47 47 5A 52 43 33 F6 81 C2
ep_only = true
; format = pe

[DIE PE-SHiELD [protector_PE-Shield.2]]
; src=DIE protector_PE-Shield.2 (protector)
signature = E8 4F 46 59 51 F5 2B F9 D1 E6 38 C2 81 C1
ep_only = true
; format = pe

[DIE PE-SHiELD [protector_PE-Shield.2]]
; src=DIE protector_PE-Shield.2 (protector)
signature = E8 4E 86 C9 4F 59 51 42 47 84 F6 86 E4 D1 CA 81 C1
ep_only = true
; format = pe

[DIE PEBundle [protector_PEBundle.2]]
; src=DIE protector_PEBundle.2 (protector)
signature = 9C 60 E8 02 ?? ?? ?? 33 C0 8B C4 83 C0 04 93 8B E3 8B 5B FC 81 EB ?? ?? ?? ?? 87 DD
ep_only = true
; format = pe

[DIE PECRYPT32 [protector_PECRYPT32.2]]
; src=DIE protector_PECRYPT32.2 (protector)
signature = E8 00 00 00 00 5B 83 EB ?? EB 85 C0 73 ?? F7 05 ?? ?? ?? ?? ?? ?? ?? ?? 58 EB 56 57 55 50 E8
ep_only = true
; format = pe

[DIE PECRYPT32 [protector_PECRYPT32.2]]
; src=DIE protector_PECRYPT32.2 (protector)
signature = E8 00 00 00 00 5B 83 EB ?? EB EB EB EB EB EB EB EB 80 BB ?? ?? ?? ?? ?? 74 ?? 83 BB ?? ?? ?? ?? ?? 74 ?? BE ?? ?? ?? ?? 03 F3 8B BB ?? ?? ?? ?? EB
ep_only = true
; format = pe

[DIE PECRYPT32 [protector_PECRYPT32.2]]
; src=DIE protector_PECRYPT32.2 (protector)
signature = E8 00 00 00 00 5B 83 EB ?? 8B 83 ?? ?? ?? ?? 53 8B EB 2B D8 2B 9D ?? ?? ?? ?? 89 9D ?? ?? ?? ?? 5B BE ?? ?? ?? ?? 03 F3 8B 93 ?? ?? ?? ?? 52 AD 0B C0 0F 84 ?? ?? ?? ?? 89 83
ep_only = true
; format = pe

[DIE PECompact [packer_PECompact.2]]
; src=DIE packer_PECompact.2 (packer)
signature = EB 06 68 ?? ?? ?? ?? C3 9C 60 BD ?? ?? ?? ?? B9 02 ?? ?? ?? B0 90 8D BD ?? ?? ?? ?? F3 AA 01 AD ?? ?? ?? ?? FF B5
ep_only = true
; format = pe

[DIE PECompact [packer_PECompact.2]]
; src=DIE packer_PECompact.2 (packer)
signature = EB 9C 60 E8 8B C4 83 ?? ?? 93 8B E3 8B ?? ?? 81 EB ?? ?? ?? ?? 87 DD 8B 85 ?? ?? ?? ?? 01 85 ?? ?? ?? ?? 66 C7 85
ep_only = true
; format = pe

[DIE PECompact [packer_PECompact.2]]
; src=DIE packer_PECompact.2 (packer)
signature = EB 9C 60 E8 83 C4 ?? 8B 44 24 ?? 50 50 5B 5D 81 ED ?? ?? ?? ?? 8B 85 ?? ?? ?? ?? 01 85 ?? ?? ?? ?? 66 C7 85
ep_only = true
; format = pe

[DIE PECompact [packer_PECompact.2]]
; src=DIE packer_PECompact.2 (packer)
signature = EB 9C 60 E8 5D 55 5B 81 ED ?? ?? ?? ?? 8B 85 ?? ?? ?? ?? 01 85 ?? ?? ?? ?? 66 C7 85
ep_only = true
; format = pe

[DIE PECompact [packer_PECompact.2]]
; src=DIE packer_PECompact.2 (packer)
signature = B8 ?? ?? ?? ?? 80 00 28 40
ep_only = true
; format = pe

[DIE PECompact [packer_PECompact.2]]
; src=DIE packer_PECompact.2 (packer)
signature = B8 ?? ?? ?? ?? 50 64 FF ?? ?? ?? ?? ?? 64 89 ?? ?? ?? ?? ?? 33 C0 89 08
ep_only = true
; format = pe

[DIE PECompact [packer_PECompact.2]]
; src=DIE packer_PECompact.2 (packer)
signature = B8 ?? ?? ?? ?? 55 53 51 57 56 52 8D 98 ?? ?? ?? ?? 8B 53 18 52 8B E8 6A 40 68 00 10 00 00 FF 73 04
ep_only = true
; format = pe

[DIE PECompact [packer_PECompact.2]]
; src=DIE packer_PECompact.2 (packer)
signature = B8 ?? ?? ?? ?? 50 64 FF 35 ?? ?? ?? ?? 64 89 25 ?? ?? ?? ?? 33 C0 89 08 00 00 00 00
ep_only = true
; format = pe

[DIE PECompact [packer_PECompact.2]]
; src=DIE packer_PECompact.2 (packer)
signature = B8 B8 ?? ?? ?? ?? 55 53 51 57 56 52 8D 98
ep_only = true
; format = pe

[DIE PECompact [packer_PECompact.2]]
; src=DIE packer_PECompact.2 (packer)
signature = EB 06 68 ?? ?? ?? ?? C3 9C 60
ep_only = true
; format = pe

[DIE PELOCKnt [protector_PE_Lock_NT.2]]
; src=DIE protector_PE_Lock_NT.2 (protector)
signature = EB 1E EB 9C EB EB 60 EB EB E8 58 40 50 C3
ep_only = true
; format = pe

[DIE PELock [protector_PELock.2]]
; src=DIE protector_PELock.2 (protector)
signature = 6A 60 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? BF 94
ep_only = true
; format = pe

[DIE PESpin [protector_PESpin.2]]
; src=DIE protector_PESpin.2 (protector)
signature = 55 48 81 EC 90 00 00 00 8D 6C 24 28 48 89 75 ?? 48 89 7D ?? 48 89 5D ?? 4C 89 45 ?? 4C 89 4D ?? 4C 89 55 ?? 4C 89 5D ?? 4C 89 65 ?? 4C 89 6D ?? 4C 89 75 ?? 4C 89 7D ?? 48 89 4D ?? 48 89 55
ep_only = true
; format = pe

[DIE PESpin [protector_PESpin.2]]
; src=DIE protector_PESpin.2 (protector)
signature = 55 48 81 EC 90 00 00 00 48 8D 6C 24 28 48 89 75 18 48 89 7D 20 48 89 5D 00 4C 89 45 28 4C 89 4D 30 4C 89 55 38 4C 89 5D 40 4C 89 65 48 4C 89 6D 50 4C 89 75 58 4C 89 7D 60 48 89 4D 08 48 89 55 10 48 2B C9 4C 8D 05
ep_only = true
; format = pe

[DIE PEncrypt [protector_PEncrypt.2]]
; src=DIE protector_PEncrypt.2 (protector)
signature = 60 9C BE ?? ?? ?? ?? 8B FE B9 ?? ?? ?? ?? BB 78 56 34 12 AD 33 C3 AB E2 FA 9D 61 E9 ?? ?? ?? FF
ep_only = true
; format = pe

[DIE PEncrypt [protector_PEncrypt.2]]
; src=DIE protector_PEncrypt.2 (protector)
signature = EB E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? 8D B5 ?? ?? ?? ?? E8 33 00 00 00 89 85
ep_only = true
; format = pe

[DIE PEncrypt [protector_PEncrypt.2]]
; src=DIE protector_PEncrypt.2 (protector)
signature = E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? 8D B5 ?? ?? ?? ?? 8B FE B9 0F 00 00 00 BB
ep_only = true
; format = pe

[DIE PEnguinCrypt [protector_PEnguinCrypt.2]]
; src=DIE protector_PEnguinCrypt.2 (protector)
signature = B8 ?? ?? ?? ?? 55 50 67 64 FF 36 00 00 67 64 89 26 00 00 BD 4B 48 43 42 B8 04 00 00 00 CC
ep_only = true
; format = pe

[DIE PIMP Installer [installer_PIMP.1]]
; src=DIE installer_PIMP.1 (installer)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 56 57 6A ?? BE ?? ?? ?? ?? 59 8D BD ?? ?? ?? ?? F3 A5 6A ?? 33 C0 59 8D BD ?? ?? ?? ?? F3 AB 8D 85 ?? ?? ?? ?? 68 ?? ?? ?? ?? 33 F6 50 56 FF
ep_only = true
; format = pe

[DIE PKLITE32 [packer_PKLITE.2]]
; src=DIE packer_PKLITE.2 (packer)
signature = 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8 55 8B EC A1
ep_only = true
; format = pe

[DIE PKLITE32 [packer_PKLITE.2]]
; src=DIE packer_PKLITE.2 (packer)
signature = 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? B8 ?? ?? ?? ?? 2B 44 24 ?? 50 E8 55 8B EC A1
ep_only = true
; format = pe

[DIE PMAKER [tool_PMaker.6]]
; src=DIE tool_PMaker.6 (tool)
signature = 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 8B 58 ?? 03 D8 0F B7 43 ?? 0F B7 4B ?? 8D 7C 18 ?? 81 3F ?? ?? ?? ?? 74 ?? 83 C7
ep_only = true
; format = pe

[DIE Pack Master [packer_Pack_Master.2]]
; src=DIE packer_Pack_Master.2 (packer)
signature = 60 E8 01 00 00 00 E8 83 C4 04 E8 01 00 00 00 E9 5D 81 ED ?? ?? ?? ?? E8 04 02 00 00 E8 EB 08 EB 02 CD 20 FF 24 24 9A 66 BE 47 46
ep_only = true
; format = pe

[DIE PackageForTheWeb [installer_PackageForTheWeb.1]]
; src=DIE installer_PackageForTheWeb.1 (installer)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 ?? ?? 53 56 57 89 65 ?? FF 15
ep_only = true
; format = pe

[DIE Packanoid [packer_Packanoid.2]]
; src=DIE packer_Packanoid.2 (packer)
signature = BF ?? ?? ?? ?? BE ?? ?? ?? ?? E8 9D 00 00 00 B8 ?? ?? ?? ?? 8B 30 8B 78 04 BB
ep_only = true
; format = pe

[DIE Packed-Infected-PE [packer_Packed_Infected_PE.2]]
; src=DIE packer_Packed_Infected_PE.2 (packer)
signature = 55 89 E5 81 EC C8 00 00 00 31 C0 31 DB 64 A1 30 00 00 00 8A 58 02 83 FB 00
ep_only = true
; format = pe

[DIE Packer64 [packer_Packer64.2]]
; src=DIE packer_Packer64.2 (packer)
signature = 48 83 EC 28 E8 97 07 00 00 48 83 C4 28 E9 6E FE FF FF CC CC CC CC
ep_only = true
; format = pe

[DIE Packman [packer_Packman.2]]
; src=DIE packer_Packman.2 (packer)
signature = 0F 85 ?? FF FF FF 8D B3 ?? ?? ?? ?? EB 3D 8B 46 0C 03 C3 50 FF 55 00 56 8B 36
ep_only = true
; format = pe

[DIE Packman [packer_Packman.2]]
; src=DIE packer_Packman.2 (packer)
signature = 60 E8 00 00 00 00 58 8D ?? ?? ?? ?? ?? 8D ?? ?? ?? ?? ?? 8D
ep_only = true
; format = pe

[DIE Packter [packer_Packter.2]]
; src=DIE packer_Packter.2 (packer)
signature = 55 B9 60 00 00 00 48 89 E5 41 57 41 56
ep_only = true
; format = pe

[DIE Paquet Builder [installer_Paquet_Builder.1]]
; src=DIE installer_Paquet_Builder.1 (installer)
signature = 55 89 E5 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 FF 35 ?? ?? ?? ?? 64 89 25 ?? ?? ?? ?? 83 EC ?? 83 EC ?? 53 56 57 89 65 ?? 68
ep_only = true
; format = pe

[DIE Paquet.1.sg [Paquet.1]]
; src=DIE Paquet.1 ()
signature = 55 8B EC 81 C4 ?? ?? ?? ?? 53 56 57 33 C0 89 85 ?? ?? ?? ?? 89 85 ?? ?? ?? ?? E8 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE Partridgesoft FileSplit Self-Merger [other_FileSplit_Self-Merger.2]]
; src=DIE other_FileSplit_Self-Merger.2 (other)
signature = 56 57 6A ?? FF 15 ?? ?? ?? ?? 8B F8 FF 15 ?? ?? ?? ?? 8A 08 8B 35 ?? ?? ?? ?? 80 F9 ?? 75 ?? 50 FF D6 8A 08 84 C9 74 ?? 80 F9 ?? 75 ?? 50 FF D6
ep_only = true
; format = pe

[DIE Patch [tool_Patch.6]]
; src=DIE tool_Patch.6 (tool)
signature = E8 55 8B EC 81 C4 ?? ?? ?? ?? 56 57 53 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? C7 45 ?? ?? ?? ?? ?? 6A ?? 68 ?? ?? ?? ?? 6A ?? E8
ep_only = true
; format = pe

[DIE Pe123 [protector_Pe123.2]]
; src=DIE protector_Pe123.2 (protector)
signature = 8B C0 60 9C E8 01 00 00 00 C3 53 E8 72 00 00 00 50 E8 1C 03 00 00 8B D8 FF D3 5B C3
ep_only = true
; format = pe

[DIE Pe123 [protector_Pe123.2]]
; src=DIE protector_Pe123.2 (protector)
signature = 8B C0 EB 01 34 60 EB 01 2A 9C EB 02 EA C8 E8 0F 00 00 00 EB 03 3D 23 23 EB 01 4A EB 01 5B C3
ep_only = true
; format = pe

[DIE PeX [packer_PeX.2]]
; src=DIE packer_PeX.2 (packer)
signature = E9 60 E8 83 C4 04 E8
ep_only = true
; format = pe

[DIE Pelles C [compiler_Pelles_C.6]]
; src=DIE compiler_Pelles_C.6 (compiler)
signature = 55 89 E5 6A FF 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 FF 35 00 00 00 00 64 89 25 00 00 00 00 83 EC 0C
ep_only = true
; format = pe

[DIE PerlApp [compiler_PerlApp.1]]
; src=DIE compiler_PerlApp.1 (compiler)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 EC ?? 53 56 57 89 65 ?? 83 65 ?? ?? 6A ?? FF 15
ep_only = true
; format = pe

[DIE Petite [packer_Petite.2]]
; src=DIE packer_Petite.2 (packer)
signature = 66 9C 60 E8 58 2C ?? 50 8B C8 8B D0 81 C1 ?? ?? ?? ?? 81 C2 ?? ?? ?? ?? 89 20 8B E1 50 81
ep_only = true
; format = pe

[DIE Petite [packer_Petite.2]]
; src=DIE packer_Petite.2 (packer)
signature = B8 ?? ?? ?? ?? 66 9C 60 50 8B D8 03 00 68 ?? ?? ?? ?? 6A ?? FF ?? ?? 8B CC 8D A0
ep_only = true
; format = pe

[DIE Petite [packer_Petite.2]]
; src=DIE packer_Petite.2 (packer)
signature = B8 ?? ?? ?? ?? 66 9C 60 50 8D 88 ?? ?? ?? ?? 8D 90 ?? ?? ?? ?? 8B DC 8B E1 68
ep_only = true
; format = pe

[DIE Petite [packer_Petite.2]]
; src=DIE packer_Petite.2 (packer)
signature = B8 ?? ?? ?? ?? 66 9C 60 50 8B D8 03 ?? 68 54 BC ?? ?? 6A ?? FF 50 18 8B CC 8D A0 54 BC
ep_only = true
; format = pe

[DIE Petite [packer_Petite.2]]
; src=DIE packer_Petite.2 (packer)
signature = B8 ?? ?? ?? ?? 66 9C 60 50 33 DB 8D 90 ?? ?? ?? ?? 68 ?? ?? ?? ?? 83 3A ?? 0F 84 ?? ?? ?? ?? 8B 0A
ep_only = true
; format = pe

[DIE Petite [packer_Petite.2]]
; src=DIE packer_Petite.2 (packer)
signature = B8 ?? ?? ?? ?? 66 9C 60 50 8B D8 03 ?? 68 ?? ?? ?? ?? 6A ?? FF 50
ep_only = true
; format = pe

[DIE Petite [packer_Petite.2]]
; src=DIE packer_Petite.2 (packer)
signature = B8 ?? ?? ?? ?? 60 8D A8 ?? ?? ?? ?? 68 ?? ?? ?? ?? 6A 40 68 00 30 00 00 68 ?? ?? ?? ?? 6A 00 FF 90 ?? ?? ?? ?? 89 44 24 1C BB ?? ?? ?? ?? 8D B5 ?? ?? ?? ?? 8B F8 50
ep_only = true
; format = pe

[DIE PolyEnE [protector_PolyEnE.2]]
; src=DIE protector_PolyEnE.2 (protector)
signature = 60 83 EC ?? C7 04 24 ?? ?? ?? ?? 58 68 ?? ?? ?? ?? 8B 0C 24 83 C4 ?? FF F0 51 FF 15 ?? ?? ?? ?? 50 EB
ep_only = true
; format = pe

[DIE PolyEnE [protector_PolyEnE.2]]
; src=DIE protector_PolyEnE.2 (protector)
signature = 60 68 ?? ?? ?? ?? 8B 04 ?? 83 C4 ?? 83 EC ?? C7 04 24 ?? ?? ?? ?? 59 50 51 FF 15 ?? ?? ?? ?? EB
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 53 56 57 41 54 41 55 41 56 41 57
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 61 D4 FF FF E8 70 DC FF FF
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 21 F6 FF FF E8 90 EA FF FF
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 59 FD FF FF E8 A8 EC FF FF
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 A5 02 00 00 E8 B0 E6 FF FF
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 E9 02 00 00 E8 64 D7 FF FF
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 65 E9 FF FF E8 AC F8 FF FF
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 5D EB FF FF E8 E8 02
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 61 25 00 00 E8 EC 01
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 6D E2 FF FF E8 9C 3A
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 E5 EF FF FF E8 44 48
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 55 0A
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 F1 01 00 00 E8 1C 1B
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 79 02 00 00 E8 60 4C
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 61 BF FF FF E8 E4 16
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 A5 06 00 00 E8 78 4F
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 91 33 00 00 E8 D0 4A
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 91 E2 FF FF E8 F0 DD FF FF
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 8D CA FF FF E8 4C DC FF FF
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 D9 10 00 00 E8 80 58
ep_only = true
; format = pe

[DIE PolyEngine [packer_PolyEngine.2]]
; src=DIE packer_PolyEngine.2 (packer)
signature = 40 55 48 8D 6C 24 E0 48 81 EC 20 01 00 00 33 D2 48 8D 4D 80 41 B8 98 00 00 00 E8 E9 F6 FF FF E8 98 F3 FF FF
ep_only = true
; format = pe

[DIE PowerBASIC [compiler_PowerBASIC.4]]
; src=DIE compiler_PowerBASIC.4 (compiler)
signature = 55 8B EC 53 56 57 BB ?? ?? ?? ?? 66 2E F7 05 ?? ?? ?? ?? ?? ?? 0F 85 ?? ?? ?? ?? 6A ?? FF 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? C7 83
ep_only = true
; format = pe

[DIE Private EXE Protector [protector_Private_EXE_Protector.2]]
; src=DIE protector_Private_EXE_Protector.2 (protector)
signature = 55 8B EC 83 C4 F4 FC 53 57 56 8B 74 24 20 8B 7C 24 24 66 81 3E 4A 43 0F 85 A5 02 00 00 83 C6 0A 33 DB
ep_only = true
; format = pe

[DIE Private EXE Protector [protector_Private_EXE_Protector.2]]
; src=DIE protector_Private_EXE_Protector.2 (protector)
signature = B8 ?? ?? ?? ?? B9 ?? 90 01 ?? BE ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 01 ?? ?? ?? C3
ep_only = true
; format = pe

[DIE Private EXE Protector [protector_Private_EXE_Protector.2]]
; src=DIE protector_Private_EXE_Protector.2 (protector)
signature = 52 BA ?? ?? ?? ?? C7 02 ?? ?? 50 ?? ?? 53 ?? ?? 51 ?? ?? 52 ?? ?? 56 ?? 57 ?? ?? 55 ?? ?? 81 EE
ep_only = true
; format = pe

[DIE Private EXE Protector [protector_Private_EXE_Protector.2]]
; src=DIE protector_Private_EXE_Protector.2 (protector)
signature = EB 08 ?? ?? 00 00 00 00 00 00 ?? 00 9C
ep_only = true
; format = pe

[DIE Private EXE Protector [protector_Private_EXE_Protector.2]]
; src=DIE protector_Private_EXE_Protector.2 (protector)
signature = EB 08 ?? ?? 00 00 00 00 00 00 ?? 00 68
ep_only = true
; format = pe

[DIE Private EXE Protector [protector_Private_EXE_Protector.2]]
; src=DIE protector_Private_EXE_Protector.2 (protector)
signature = 60 64 FF 35 ?? ?? ?? ?? B9 ?? ?? ?? ?? 89 CE 81 C6 ?? ?? ?? ?? BA ?? ?? ?? ?? BD ?? ?? ?? ?? 8B 06 83 C6 ?? 8B 1E 89 DF FC F8 29 C3 33 DD 31 C3 89 1E
ep_only = true
; format = pe

[DIE Private EXE Protector [protector_Private_EXE_Protector.2]]
; src=DIE protector_Private_EXE_Protector.2 (protector)
signature = 51 B9 ?? ?? ?? ?? C7 01 ?? ?? ?? ?? 59 FF 35 ?? ?? ?? ?? C3
ep_only = true
; format = pe

[DIE Private EXE Protector [protector_Private_EXE_Protector.2]]
; src=DIE protector_Private_EXE_Protector.2 (protector)
signature = 53 BB ?? ?? ?? ?? C7 03 ?? ?? ?? ?? 5B FF 35 ?? ?? ?? ?? C3
ep_only = true
; format = pe

[DIE Private EXE Protector [protector_Private_EXE_Protector.2]]
; src=DIE protector_Private_EXE_Protector.2 (protector)
signature = EB 08 ?? ?? 00 00 00 00 00 00 7? 00 9C
ep_only = true
; format = pe

[DIE Private EXE Protector [protector_Private_EXE_Protector.2]]
; src=DIE protector_Private_EXE_Protector.2 (protector)
signature = EB 08 ?? ?? 00 00 00 00 00 00 7? 00 68
ep_only = true
; format = pe

[DIE Protect Disc [protector_Protect_Disc.2]]
; src=DIE protector_Protect_Disc.2 (protector)
signature = 36 3E 26 8A C0 60 E8 55 8B EC 83 EC ?? B8 ?? ?? ?? ?? 8B 7D ?? 2B F8 E8
ep_only = true
; format = pe

[DIE Protect Disc [protector_Protect_Disc.2]]
; src=DIE protector_Protect_Disc.2 (protector)
signature = 36 3E 26 8A C0 60 E8 5F 81 EF ?? ?? ?? ?? BE ?? ?? ?? ?? 8B 87 ?? ?? ?? ?? 03 C6 57 56 8C A7
ep_only = true
; format = pe

[DIE Protection Plus [protector_Protection_Plus.2]]
; src=DIE protector_Protection_Plus.2 (protector)
signature = 50 60 29 C0 64 FF 30 E8 ?? ?? ?? ?? 5D 83 ED ?? 89 E8 89 A5 ?? ?? ?? ?? 2B 85 ?? ?? ?? ?? 89 85 ?? ?? ?? ?? 8D 85 ?? ?? ?? ?? 50 8B 00 85 C0 0F 85
ep_only = true
; format = pe

[DIE PureBasic [compiler_PureBasic.4]]
; src=DIE compiler_PureBasic.4 (compiler)
signature = 68 ?? ?? 00 00 68 00 00 00 00 68 ?? ?? ?? 00 E8 ?? ?? ?? 00 83 C4 0C 68 00 00 00 00 E8 ?? ?? ?? 00 A3
ep_only = true
; format = pe

[DIE PureBasic [compiler_PureBasic.4]]
; src=DIE compiler_PureBasic.4 (compiler)
signature = 83 7C 24 08 01 75 ?? 8B 44 24 04 A3 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE PureBasic [compiler_PureBasic.4]]
; src=DIE compiler_PureBasic.4 (compiler)
signature = 48 83 EC ?? 49 C7 C0 ?? ?? ?? ?? 48 31 D2 48 B9 ?? ?? ?? ?? ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 31 C9 E8
ep_only = true
; format = pe

[DIE QrYPt0r [protector_QrYPt0r.2]]
; src=DIE protector_QrYPt0r.2 (protector)
signature = EB E8 64 FF 35 00 00 00 00
ep_only = true
; format = pe

[DIE QuickPack NT [protector_QuickPack_NT.2]]
; src=DIE protector_QuickPack_NT.2 (protector)
signature = 4D 5A 90 EB 52 E9 E8 5D 8D AD ?? ?? ?? ?? 8D 9D ?? ?? ?? ?? 8D ?? ?? ?? 50 6A ?? 68 ?? ?? ?? ?? 55 FF 53
ep_only = true
; format = pe

[DIE R!SC Process Patcher [tool_RPP.6]]
; src=DIE tool_RPP.6 (tool)
signature = 68 ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 6A ?? 6A ?? 6A ?? 6A ?? 6A ?? 6A ?? 6A ?? 68 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE RAR (custom) [sfx_rar.1]]
; src=DIE sfx_rar.1 (sfx)
signature = 55 8B EC 83 C4 ?? 53 56 57 E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 E8
ep_only = true
; format = pe

[DIE RAR (custom) [sfx_rar.1]]
; src=DIE sfx_rar.1 (sfx)
signature = A1 ?? ?? ?? ?? C1 E0 ?? A3
ep_only = true
; format = pe

[DIE RDG Tejon Crypter [cryptor_RDG_Tejon_Crypter.2]]
; src=DIE cryptor_RDG_Tejon_Crypter.2 (cryptor)
signature = 68 50 17 10 01 E8 EE FF FF FF 00 00 00 00 00 00 30 00 00 00 38 00 00 01 00 00 00 00 B3 65 D0 B8 91 9C E1 45 AA 1B EE E0 C8 04 67 EE
ep_only = true
; format = pe

[DIE REVProt [protector_REVProt.2]]
; src=DIE protector_REVProt.2 (protector)
signature = E8 31 C0 64 FF 30 64 89 20 64 8F 05 ?? ?? ?? ?? 83 C4 ?? 60 E8 83 C4 ?? E8 5D 81 ED ?? ?? ?? ?? 60 B9
ep_only = true
; format = pe

[DIE RJoiner [joiner_RJoiner.1]]
; src=DIE joiner_RJoiner.1 (joiner)
signature = 55 8B EC 81 EC 0C 02 00 00 8D 85 F4 FD FF FF 56 50 68 04 01 00 00 FF 15
ep_only = true
; format = pe

[DIE RJoiner [joiner_RJoiner.1]]
; src=DIE joiner_RJoiner.1 (joiner)
signature = 55 8B EC 81 EC 0C 01 00 00 8D 85 F4 FE FF FF 56 50 68 04 01 00 00 FF 15
ep_only = true
; format = pe

[DIE RJoiner [joiner_RJoiner.1]]
; src=DIE joiner_RJoiner.1 (joiner)
signature = E8 03 FD FF FF 6A 00 E8 0C 00 00 00 FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25
ep_only = true
; format = pe

[DIE RLP [protector_RLP.2]]
; src=DIE protector_RLP.2 (protector)
signature = 68 00 ?? ?? 00 E8 01 00 00 00 C3 C3
ep_only = true
; format = pe

[DIE RLPack [packer_RLPack.2]]
; src=DIE packer_RLPack.2 (packer)
signature = EB 9C 60 E8 ?? ?? ?? ?? 33 C0 8B C4 83 C0 ?? 93 8B E3
ep_only = true
; format = pe

[DIE ROPacker [packer_ROPacker.2]]
; src=DIE packer_ROPacker.2 (packer)
signature = 48 83 EC 28 48 8B 05 ?? ?? ?? ?? C7 00 00 00 00 00 E8 ?? FD FF FF 90 90 48 83 C4 28 C3
ep_only = true
; format = pe

[DIE ReWolf Virtualizer [protector_ReWolf_Virtualizer.2]]
; src=DIE protector_ReWolf_Virtualizer.2 (protector)
signature = E8 00 00 00 00 5B
ep_only = true
; format = pe

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = F3 0F 1E FB 31 ED 5E 89 E1 83 E4 ?? 50 54 52 E8 ?? ?? ?? ?? 81 C3
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 31 ED 5E 89 E1 83 E4 ?? 50 54 52 E8 ?? ?? ?? ?? 81 C3
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 31 ED 89 E0 83 E4 ?? 50 50 E8 ?? ?? ?? ?? 81 04
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 48 31 ED 48 89 E7 48 8D 35 ?? ?? ?? ?? 48 83 E4 ?? E8 48 8B 37 48 8D 57 ?? 45 31 C9 4C 8D 05 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? 48 8D 3D 55 41 57 41 56
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = F3 0F 1E FA 31 ED 49 89 D1 5E 48 89 E2 48 83 E4 ?? 50 54 45 31 C0 31 C9 48 8D 3D 50 48 89 F1 48 63 D7 48 8D 05 55 41 57 41 56
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = F3 0F 1E FA 31 ED 49 89 D1 5E 48 89 E2 48 83 E4 ?? 50 54 4C 8D 05 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? 48 8D 3D 50 48 89 F1 48 63 D7 48 8D 05 41 56
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = F3 0F 1E FA 31 ED 49 89 D1 5E 48 89 E2 48 83 E4 ?? 50 54 4C 8D 05 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? 48 8D 3D 50 48 89 F1 48 63 D7 48 8D 05 55 41 57 41 56
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = F3 0F 1E FA 31 ED 49 89 D1 5E 48 89 E2 48 83 E4 ?? 50 54 45 31 C0 31 C9 48 8D 3D 55 41 57 41 56
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = F3 0F 1E FA 31 ED 49 89 D1 5E 48 89 E2 48 83 E4 ?? 50 54 45 31 C0 31 C9 48 8D 3D 41 57 41 56
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = F3 0F 1E FA 31 ED 49 89 D1 5E 48 89 E2 48 83 E4 ?? 50 54 45 31 C0 31 C9 48 8D 3D 50 48 89 F1 48 63 D7 48 8D 05 53
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = F3 0F 1E FA 31 ED 49 89 D1 5E 48 89 E2 48 83 E4 ?? 50 54 45 31 C0 31 C9 48 8D 3D 55 48 89 E5 41 57 41 56
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 31 ED 49 89 D1 5E 48 89 E2 48 83 E4 ?? 50 54 45 31 C0 31 C9 48 8D 3D 41 57 41 56
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 31 ED 49 89 D1 5E 48 89 E2 48 83 E4 ?? 50 54 4C 8D 05 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? 48 8D 3D 50 48 89 F1 48 63 D7 48 8D 05 55 41 57 41 56
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 31 ED 49 89 D1 5E 48 89 E2 48 83 E4 ?? 50 54 4C 8D 05 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? 48 8D 3D 41 57 41 56
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 48 31 ED 48 89 E7 48 8D 35 ?? ?? ?? ?? 48 83 E4 ?? E8 48 81 EC ?? ?? ?? ?? 8B 07 49 89 F8 FF C0 48 98
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 48 31 ED 48 89 E7 48 8D 35 ?? ?? ?? ?? 48 83 E4 ?? E8 48 81 EC ?? ?? ?? ?? 8B 07 83 C0 ?? 48 98
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 48 31 ED 48 89 E7 48 8D 35 ?? ?? ?? ?? 48 83 E4 ?? E8 8B 37 48 8D 57 ?? 48 8D 3D 41 57 41 56
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 1D 00 80 D2 1E 00 80 D2 E0 03 00 91 ?? ?? ?? ?? 21 00 00 91 1F EC 7C 92
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 1F 20 03 D5 1D 00 80 D2 1E 00 80 D2 E5 03 00 AA E1 03 40 F9 E2 23 00 91 E6 03 00 91
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 1D 00 80 D2 1E 00 80 D2 E5 03 00 AA E1 03 40 F9 E2 23 00 91 E6 03 00 91
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 1D 00 80 D2 1E 00 80 D2 FD 03 00 91 E5 03 00 AA E1 03 40 F9 E2 23 00 91 E6 03 00 91
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 00 B0 A0 E3 00 E0 A0 E3 04 10 9D E4 0D 20 A0 E1 04 20 2D E5 04 00 2D E5
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 00 B0 A0 E3 00 E0 A0 E3 10 10 9F E5 01 10 8F E0 0D 00 A0 E1 0F C0 C0 E3
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = F0 00 0B 4F F0 00 0E 03 49 79 44 68 46 20 F0 0F 0C E5 46 00 F0 02 F8
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = F0 00 0B 4F F0 00 0E 02 BC 6A 46 04 B4 01 B4 DF F8 24 A0 08 A3 9A 44 DF
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = F0 00 0B 4F F0 00 0E 5D F8 04 1B 6A 46 4D F8 04 2D 4D F8 04 0D DF F8 28
ep_only = true
; format = elf

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 48 83 EC ?? E8 48 89 5C 24 ?? 55 48 8B EC 48 83 EC ?? 48 8B 05 ?? ?? ?? ?? 48 BB ?? ?? ?? ?? ?? ?? ?? ?? 48 3B C3
ep_only = true
; format = pe

[DIE Rust [compiler_Rust.4]]
; src=DIE compiler_Rust.4 (compiler)
signature = 48 89 5C 24 ?? 48 89 74 24 ?? 57 48 83 EC ?? 49 8B F8 8B DA 48 8B F1 83 FA ?? 75 ?? E8 48 89 5C 24 ?? 55 48 8B EC 48 83 EC ?? 48 8B 05 ?? ?? ?? ?? 48 BB ?? ?? ?? ?? ?? ?? ?? ?? 48 3B C3
ep_only = true
; format = pe

[DIE Rust.4.sg [Rust.4]]
; src=DIE Rust.4 ()
signature = E8 ?? ?? ?? ?? E9 ?? ?? ?? ?? CC CC CC CC CC
ep_only = true
; format = pe

[DIE Rust.4.sg [Rust.4]]
; src=DIE Rust.4 ()
signature = 48 83 EC 28 E8 ?? ?? ?? ?? 48 83 C4 28 E9 ?? ?? ?? ?? CC CC CC CC
ep_only = true
; format = pe

[DIE SC Obfuscator [protector_SC_Obfuscator.2]]
; src=DIE protector_SC_Obfuscator.2 (protector)
signature = 60 33 C9 8B 1D ?? ?? ?? ?? 03 1D ?? ?? ?? ?? 8A 04 19 84 C0 74 ?? 3C ?? 74 ?? 34 ?? 88 04 19 41 3B 0D ?? ?? ?? ?? 75 ?? A1 ?? ?? ?? ?? 01 05 ?? ?? ?? ?? 61 FF 25
ep_only = true
; format = pe

[DIE SC Pack [packer_SC_Pack.2]]
; src=DIE packer_SC_Pack.2 (packer)
signature = 55 8B EC 83 C4 ?? 53 56 57 8D 7D ?? 50 E8 ?? ?? ?? ?? 58 25 ?? ?? ?? ?? 05 ?? ?? ?? ?? 89 45
ep_only = true
; format = pe

[DIE SCREEN2EXE/SCREEN2SWF [packer_scr2exe.2]]
; src=DIE packer_scr2exe.2 (packer)
signature = E8 ?? ?? ?? ?? E9 ?? ?? ?? ?? 8B FF 55 8B EC 83 EC ?? 53 56
ep_only = true
; format = pe

[DIE SDProtector [protector_SDProtector.2]]
; src=DIE protector_SDProtector.2 (protector)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 50 83 EC 08
ep_only = true
; format = pe

[DIE SFXRun [joiner_SFXRun.1]]
; src=DIE joiner_SFXRun.1 (joiner)
signature = FF 15 ?? ?? ?? ?? 80 38 ?? 75 ?? 8A 48 ?? 40 80 F9 ?? 74 ?? 84 C9 75 ?? EB ?? 40 8A 08 80 F9 ?? 74 ?? 80 F9 ?? 74
ep_only = true
; format = pe

[DIE SHIROUZU Hiroaki and FastCopy Lab Installer 1996-2024 [installer_SHIROUZU_Hiroaki_installer.1]]
; src=DIE installer_SHIROUZU_Hiroaki_installer.1 (installer)
signature = E8 ?? ?? 00 00 E9
ep_only = true
; format = pe

[DIE SLVc0deProtector [protector_SLVc0deProtector.2]]
; src=DIE protector_SLVc0deProtector.2 (protector)
signature = E8 00 00 00 00 58 C6 00 EB C6 40 01 08 FF E0 E9 52
ep_only = true
; format = pe

[DIE SQX Archive Installer 2002 [installer_sqx.1]]
; src=DIE installer_sqx.1 (installer)
signature = 55 8B EC 83 EC 44
ep_only = true
; format = pe

[DIE SVK Protector [protector_SVK_Protector.2]]
; src=DIE protector_SVK_Protector.2 (protector)
signature = 60 E8 00 00 00 00 5D 81 ED 06 00 00 00 EB 05 B8 ?? ?? ?? ?? 64 A0 23
ep_only = true
; format = pe

[DIE SVK Protector [protector_SVK_Protector.2]]
; src=DIE protector_SVK_Protector.2 (protector)
signature = E8 00 00 00 00 5D 81 ED 06 00 00 00 EB 05 B8 ?? ?? ?? ?? 64 A0 23
ep_only = true
; format = pe

[DIE SVK Protector [protector_SVK_Protector.2]]
; src=DIE protector_SVK_Protector.2 (protector)
signature = 60 E8 00 00 00 00 5D 81 ED 06 00 00 00 74 ?? 75 ?? ?? ?? ?? 64 A0 23
ep_only = true
; format = pe

[DIE SafeDisc [protector_SafeDisc.2]]
; src=DIE protector_SafeDisc.2 (protector)
signature = 55 8B EC 60 BB ?? ?? ?? ?? 33 C9 8A 0D ?? ?? ?? ?? 85 C9 74 ?? B8 ?? ?? ?? ?? 2B C3 83 E8 ?? EB
ep_only = true
; format = pe

[DIE Safenet RMS (Sentinel) [protector_Safenet_RMS.2]]
; src=DIE protector_Safenet_RMS.2 (protector)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 57 C7 85 ?? ?? ?? ?? ?? ?? ?? ?? C7 45 ?? ?? ?? ?? ?? C7 45 ?? ?? ?? ?? ?? C7 45 ?? ?? ?? ?? ?? C7 85 ?? ?? ?? ?? ?? ?? ?? ?? C7 45 ?? ?? ?? ?? ?? 8B 45 ?? A3 ?? ?? ?? ?? 83 3D ?? ?? ?? ?? ?? 74 ?? E9
ep_only = true
; format = pe

[DIE Safengine Shielden [protector_Safengine_Shielden.2]]
; src=DIE protector_Safengine_Shielden.2 (protector)
signature = EB E9 E8 ?? ?? ?? ?? 53 61 66 65 6E 67 69 6E 65 20 53 68 69 65 6C 64 65 6E
ep_only = true
; format = pe

[DIE Safengine Shielden [protector_Safengine_Shielden.2]]
; src=DIE protector_Safengine_Shielden.2 (protector)
signature = E8 ?? ?? ?? ?? 53 68 69 65 6C 64 65 6E
ep_only = true
; format = pe

[DIE ScanTime UnDetectable [cryptor_STUD.2]]
; src=DIE cryptor_STUD.2 (cryptor)
signature = 68 2C 11 40 00 E8 F0 FF FF FF 00 00 00 00 00 00 30 00 00 00 38 00 00 00 00 00 00 00 37 BB 71 EC A4 E1 98 4C 9B FE 8F 0F FA 6A 07 F6
ep_only = true
; format = pe

[DIE SecuPack [packer_SecuPack.2]]
; src=DIE packer_SecuPack.2 (packer)
signature = 55 8B EC 83 C4 F0 53 56 57 33 C0 89 45 F0 B8 CC 3A 40 00 E8 E0 FC FF FF 33 C0 55 68 EA 3C 40 00 64 FF 30 64 89 20 6A 00 68 80 00 00 00 6A 03 6A 00 6A
ep_only = true
; format = pe

[DIE Secure Shade [protector_Secure_Shade.2]]
; src=DIE protector_Secure_Shade.2 (protector)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 57 BE ?? ?? ?? ?? 8D 7D ?? 8D 45 ?? A5 A5 A5 A5 6A ?? 50 A4 E8 ?? ?? ?? ?? 8B 1D ?? ?? ?? ?? 59 59 68 ?? ?? ?? ?? FF D3
ep_only = true
; format = pe

[DIE Sentinel SuperPro [protector_DS.Sentinel_SuperPro.2]]
; src=DIE protector_DS.Sentinel_SuperPro.2 (protector)
signature = 68 ?? ?? ?? ?? 6A 01 6A 00 FF 15 ?? ?? ?? ?? A3 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 33 C9 3D B7 00 00 00 A1
ep_only = true
; format = pe

[DIE Sentinel SuperPro [protector_DS.Sentinel_SuperPro.2]]
; src=DIE protector_DS.Sentinel_SuperPro.2 (protector)
signature = A1 ?? ?? ?? ?? 55 8B ?? ?? ?? 85 C0 74 ?? 85 ED 75 ?? A1 ?? ?? ?? ?? 50 55 FF 15 ?? ?? ?? ?? 8B 0D
ep_only = true
; format = pe

[DIE Sentinel SuperPro [protector_DS.Sentinel_SuperPro.2]]
; src=DIE protector_DS.Sentinel_SuperPro.2 (protector)
signature = A1 ?? ?? ?? ?? 85 C0 0F 85 ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? 33 C0 50 C7 04 85 ?? ?? ?? ?? ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE Setup Factory [installer_Setup_Factory.1]]
; src=DIE installer_Setup_Factory.1 (installer)
signature = 55 8B EC 6A FF 68 ?? 61 40 00 68 ?? 43 40 00 64 A1 00 00 00 00 50 64 89 25 00 00 00 00
ep_only = true
; format = pe

[DIE Setup Factory [installer_Setup_Factory.1]]
; src=DIE installer_Setup_Factory.1 (installer)
signature = ?? ?? ?? ?? ?? ?? 90 61 40 00
ep_only = true
; format = pe

[DIE Setup Factory [installer_Setup_Factory.1]]
; src=DIE installer_Setup_Factory.1 (installer)
signature = E8 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? 3B C7 BB ?? ?? ?? ?? 74 ?? 85 C3 74 ?? F7 D0 A3 ?? ?? ?? ?? EB
ep_only = true
; format = pe

[DIE Setup Factory [installer_Setup_Factory.1]]
; src=DIE installer_Setup_Factory.1 (installer)
signature = 48 83 EC ?? E8 48 89 5C 24 ?? 57 48 83 EC ?? 48 8B 05 ?? ?? ?? ?? 48 83 64 24 ?? ?? 48 BF ?? ?? ?? ?? ?? ?? ?? ?? 48 3B C7 74 ?? 48 F7 D0 48 89 05 ?? ?? ?? ?? EB
ep_only = true
; format = pe

[DIE Setup-Specialist [installer_Setup-Specialist.1]]
; src=DIE installer_Setup-Specialist.1 (installer)
signature = A1 ?? ?? ?? ?? C1 E0 ?? A3 ?? ?? ?? ?? 57 51 33 C0 BF ?? ?? ?? ?? B9 ?? ?? ?? ?? 3B CF 76
ep_only = true
; format = pe

[DIE Sexe Crypter [cryptor_Sexe_Crypter.2]]
; src=DIE cryptor_Sexe_Crypter.2 (cryptor)
signature = 55 8B EC 83 C4 EC 53 56 57 33 C0 89 45 EC B8 ?? ?? ?? ?? E8 30 FA FF FF 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89
ep_only = true
; format = pe

[DIE Sfx Custom Action [installer_SfxCA.1]]
; src=DIE installer_SfxCA.1 (installer)
signature = 48 89 5C 24 ?? 48 89 74 24 ?? 57 48 83 EC ?? 49 8B F8 8B DA 48 8B F1 83 FA ?? 75 ?? E8 ?? ?? ?? ?? 4C 8B C7
ep_only = true
; format = pe

[DIE Shrinker [protector_Shrinker.2]]
; src=DIE protector_Shrinker.2 (protector)
signature = 55 8B EC 56 57 75 65 68 00 01 00 00 E8
ep_only = true
; format = pe

[DIE Shrinker [protector_Shrinker.2]]
; src=DIE protector_Shrinker.2 (protector)
signature = 83 3D ?? ?? ?? ?? ?? 55 8B EC 56 57 75 ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 83 ?? ?? 8B ?? ?? A3 ?? ?? ?? ?? 85 F6 74 ?? 68
ep_only = true
; format = pe

[DIE Shrinker [protector_Shrinker.2]]
; src=DIE protector_Shrinker.2 (protector)
signature = 83 3D ?? ?? ?? ?? ?? 55 8B EC 56 57 75 ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 83 ?? ?? 8B ?? ?? A3 ?? ?? ?? ?? 85 F6 74 ?? 83
ep_only = true
; format = pe

[DIE Shrinker [protector_Shrinker.2]]
; src=DIE protector_Shrinker.2 (protector)
signature = 80 3D ?? ?? ?? ?? ?? 53 56 8B 74 24 ?? 57 55 75 ?? 85 F6 74 ?? 68 ?? ?? ?? ?? 8B 3D ?? ?? ?? ?? 68 ?? ?? ?? ?? 56 FF D7
ep_only = true
; format = pe

[DIE Simple Pack [packer_Simple_Pack.2]]
; src=DIE packer_Simple_Pack.2 (packer)
signature = 60 E8 5B 8D 5B ?? 6A ?? FF 93 ?? ?? ?? ?? 89 C5 8B 7D ?? 8D 74 ?? ?? 8D BE ?? ?? ?? ?? 8B 86 ?? ?? ?? ?? 09 C0 75 ?? 8D 83 ?? ?? ?? ?? 50 6A ?? 68 ?? ?? ?? ?? 55 FF 93
ep_only = true
; format = pe

[DIE Simple Pack [packer_Simple_Pack.2]]
; src=DIE packer_Simple_Pack.2 (packer)
signature = 60 E8 5B 8D 5B ?? BD ?? ?? ?? ?? 8B 7D ?? 8D 74 ?? ?? 8D BE ?? ?? ?? ?? 0F B7 76 ?? 4E 8B 47 ?? 09 C0 74 ?? 0F B7 47 ?? 09 C0 74 ?? 6A ?? 68 ?? ?? ?? ?? FF 77 ?? 6A ?? FF 93
ep_only = true
; format = pe

[DIE Simple UPX Cryptor [cryptor_Simple_UPX_Cryptor.2]]
; src=DIE cryptor_Simple_UPX_Cryptor.2 (cryptor)
signature = 60 B8 ?? ?? ?? ?? B9 ?? ?? 00 00 80 34 08 ?? E2 FA 61 68 ?? ?? ?? ?? C3
ep_only = true
; format = pe

[DIE SimpleDpack [packer_SimpleDpack.2]]
; src=DIE packer_SimpleDpack.2 (packer)
signature = E8 27 00 00 00 E8 04 01 00 00 A1 28 ?? ?? ?? 03 05 24 ?? ?? ?? 83 25 AC ?? ?? ?? 00 A3 A8 ?? ?? ?? E8 1F 02 00 00 E8 CE FF FF FF
ep_only = true
; format = pe

[DIE Smart Install Maker [installer_Smart_Install_Maker.1]]
; src=DIE installer_Smart_Install_Maker.1 (installer)
signature = 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? E8 53 8B D8 33 C0 A3 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? A1 ?? ?? ?? ?? A3 ?? ?? ?? ?? 33 C0 A3
ep_only = true
; format = pe

[DIE Soft Defender [protector_Soft_Defender.2]]
; src=DIE protector_Soft_Defender.2 (protector)
signature = 74 74 78 68 A2 AF 47 01 59 E8
ep_only = true
; format = pe

[DIE Soft Defender [protector_Soft_Defender.2]]
; src=DIE protector_Soft_Defender.2 (protector)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? BA 01 00 00
ep_only = true
; format = pe

[DIE Soft Defender [protector_Soft_Defender.2]]
; src=DIE protector_Soft_Defender.2 (protector)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? BE 01 00 00
ep_only = true
; format = pe

[DIE SoftProtect [protector_SoftProtect.2]]
; src=DIE protector_SoftProtect.2 (protector)
signature = E8 ?? ?? 00 00 8D 85 ?? ?? 00 00 C7 00 00 00 00 00 E8 ?? ?? 00 00 E8 ?? ?? 00 00 8D 85 ?? ?? 00 00 50 E8 ?? ?? 00 00 83
ep_only = true
; format = pe

[DIE SoftProtect [protector_SoftProtect.2]]
; src=DIE protector_SoftProtect.2 (protector)
signature = EB 01 E3 60 E8 03 ?? ?? ?? D2 EB 0B 58 EB 01 48 40 EB 01 35 FF E0 E7 61 60 E8 03
ep_only = true
; format = pe

[DIE SoftSentry [protector_SoftSentry.2]]
; src=DIE protector_SoftSentry.2 (protector)
signature = 55 8B EC 83 EC ?? 53 56 57 E9
ep_only = true
; format = pe

[DIE Softlocx [protection_Softlocx.1]]
; src=DIE protection_Softlocx.1 (protection)
signature = EB 55 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? 8B C5 55 60 9C 2B 85 ?? ?? ?? ?? 89 85 ?? ?? ?? ?? FF 74
ep_only = true
; format = pe

[DIE Software Compress [packer_Software_Compress.2]]
; src=DIE packer_Software_Compress.2 (packer)
signature = E8 00 00 00 00 81 2C 24 AA 1A 41 00 5D E8 00 00 00 00 83 2C 24 6E 8B 85 5D 1A 41 00
ep_only = true
; format = pe

[DIE Sony Windows Installer [installer_Sony_Windows_Installer.1]]
; src=DIE installer_Sony_Windows_Installer.1 (installer)
signature = 48 83 EC ?? E8 48 89 5C ?? ?? 57 48 83 EC ?? 48 8B ?? ?? ?? ?? ?? 48 83 64 24 ?? ?? 48 BF ?? ?? ?? ?? ?? ?? ?? ?? 48 3B C7 74
ep_only = true
; format = pe

[DIE SpeedCommander [sfx_SpeedCommander.1]]
; src=DIE sfx_SpeedCommander.1 (sfx)
signature = 60 BE 00 40 82 00 8D BE 00 D0 BD FF 57 EB 0B 90 8A 06 46
ep_only = true
; format = pe

[DIE Squishy [packer_Squishy.2]]
; src=DIE packer_Squishy.2 (packer)
signature = 55 FC E8 25 00 00 00 48 8D 05 D5 00 00 00 E8 ?? ?? ?? 00 48 8B 05 20 01 00 00 48 8B 1D 21 01 00 00 E8
ep_only = true
; format = pe

[DIE StarForce [protector_StarForce.2]]
; src=DIE protector_StarForce.2 (protector)
signature = 60 E8 00 00 00 00 58 83 C0 08
ep_only = true
; format = pe

[DIE SteamStub [protection_SteamStub.5]]
; src=DIE protection_SteamStub.5 (protection)
signature = E8 00 00 00 00 50 53 51 52 56 57 55 8B 44 24 ?? 2D ?? ?? ?? ?? 8B CC 83 E4 ?? 51 51 51 50 E8 ?? ?? ?? ?? 83 C4 ?? 59 59 59 8B E1 89 44 24 ?? 5D 5F 5E 5A 59 5B 58 C3
ep_only = true
; format = pe

[DIE SteamStub [protection_SteamStub.5]]
; src=DIE protection_SteamStub.5 (protection)
signature = E8 00 00 00 00 50 53 51 52 56 57 55 41 50 41 51 41 52 41 53 41 54 41 55 41 56 41 57 48 8B 4C 24 ?? 48 81 E9 ?? ?? ?? ?? 48 8B C4 48 83 E4 ?? 50 50 48 83 EC ?? E8 ?? ?? ?? ?? 48 83 C4 ?? 59 59
ep_only = true
; format = pe

[DIE Stone's PE Encryptor [cryptor_Stones_PE_Encryptor.2]]
; src=DIE cryptor_Stones_PE_Encryptor.2 (cryptor)
signature = 55 57 56 52 51 53 E8 ?? ?? ?? ?? 5D 8B D5 81 ED ?? ?? ?? ?? 2B 95 ?? ?? ?? ?? 83 EA 0B 89 95
ep_only = true
; format = pe

[DIE Stone's PE Encryptor [cryptor_Stones_PE_Encryptor.2]]
; src=DIE cryptor_Stones_PE_Encryptor.2 (cryptor)
signature = 53 51 52 56 57 55 E8 ?? ?? ?? ?? 5D 81 ED ?? ?? ?? ?? FF 95 ?? ?? ?? ?? B8 ?? ?? ?? ?? 03 C5 2B 85
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = A4 ?? ?? ?? 00 00 00 00 FF FF FF FF 3C ?? ?? ?? 94 ?? ?? ?? D8 ?? ?? ?? 00 00 00 00 FF FF FF FF B8
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = 55 8B EC 83 C4 F4 56 57 53 BE ?? ?? ?? ?? B8 00 00 ?? ?? 89 45 FC 89 C2 8B 46 0C 09 C0 0F 84
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = BE ?? ?? ?? ?? B8 00 00 ?? ?? 89 45 FC 89 C2 8B 46 0C 09 C0 0F 84 ?? 00 00 00 01 D0 89 C3 50 FF 15
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = E8 E8 00 00 00 00 ?? ?? ?? ?? ?? ?? 8B 1C 24 81 EB ?? ?? ?? ?? B8 ?? ?? ?? ?? 50 6A ?? 68
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = 50 68 ?? ?? ?? ?? 58 81 E0 ?? ?? ?? ?? E9 ?? ?? ?? 00 87 0C 24 59 E8 ?? ?? ?? 00 89 45 F8 E9
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = 50 8B C6 87 04 24 68 ?? ?? ?? ?? 5E E9 ?? ?? ?? ?? 85 C8 E9 ?? ?? ?? ?? 81 C3 ?? ?? ?? ?? 0F 81
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = E8 00 00 00 00 58 ?? ?? ?? ?? ?? 8B 1C 24 81 EB ?? ?? ?? ?? B8 ?? ?? ?? ?? 50 6A 04 68 00 10 00 00 50 6A 00 B8
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = CC ?? ?? ?? 00 00 00 00 FF FF FF FF 3C ?? ?? ?? B4 ?? ?? ?? 08 ?? ?? ?? 00 00 00 00 FF FF FF FF E8
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = 51 68 ?? ?? ?? ?? 59 81 F1 12 3C CB 98 E9 53 2C 00 00 F7 D7 E9 EB 60 00 00 83 45 F8 02 E9 E3 36 00 00
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = 68 ?? ?? ?? ?? E9 ?? ?? ?? FF 50 C1 C8 18 89 05 ?? ?? ?? ?? C3 C1 C0 18 51 E9 ?? ?? ?? FF 84 C0 0F 84
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = 50 68 ?? ?? ?? ?? 58 C1 C0 0F E9 ?? ?? ?? 00 87 04 24 58 89 45 FC E9 ?? ?? ?? FF FF 05 ?? ?? ?? ?? E9
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = 51 68 ?? ?? ?? ?? 87 2C 24 8B CD 5D 81 E1 ?? ?? ?? ?? E9 ?? ?? ?? 00 89 45 F8 51 68 ?? ?? ?? ?? 59 81 F1
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = 56 57 53 31 DB 89 C6 89 D7 0F B6 06 89 C2 83 E0 1F C1 EA 05 74 2D 4A 74 15 8D 5C 13 02 46 C1 E0 08 89
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = 55 8B EC 83 C4 EC FC 53 57 56 89 45 FC 89 55 F8 89 C6 89 D7 66 81 3E 4A 43 0F 85 23 01 00 00 83 C6 0A
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = E8 31 C0 64 FF 30 64 89 20 64 8F 05 ?? ?? ?? ?? 83 C4 ?? E9 60 E8 83 C4
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = E8 31 C0 64 FF 30 64 89 20 CC C3
ep_only = true
; format = pe

[DIE Strongbit EXECryptor [protector_Strongbit_EXECryptor.2]]
; src=DIE protector_Strongbit_EXECryptor.2 (protector)
signature = E9 ?? ?? ?? ?? 66 9C 60 50 8D 88 ?? ?? ?? ?? 8D 90 ?? ?? ?? ?? 8B DC 8B E1
ep_only = true
; format = pe

[DIE Symantec C/C++ [compiler_Symantec_C.6]]
; src=DIE compiler_Symantec_C.6 (compiler)
signature = 83 EC 08 53 55 56 57 8B 7C 24 ?? 8B 74 24 ?? 8B 6C 24 ?? FF 15 ?? ?? ?? ?? 89 44 24 ?? A9 ?? ?? ?? ?? 74 ?? 80 7C 24
ep_only = true
; format = pe

[DIE Synactis In-The-Box Installer [installer_Synactis_In-The-Box_Installer.1]]
; src=DIE installer_Synactis_In-The-Box_Installer.1 (installer)
signature = 55 8B EC 83 C4 F0 B8
ep_only = true
; format = pe

[DIE Synactis In-The-Box Installer [installer_Synactis_In-The-Box_Installer.1]]
; src=DIE installer_Synactis_In-The-Box_Installer.1 (installer)
signature = 41 6C 6C 20 49 6E 2D 54 68 65 2D 42 6F 78 20 49 6E 73 74 61 6C 6C 65 72
ep_only = true
; format = pe

[DIE TAGES [protector_Tages.2]]
; src=DIE protector_Tages.2 (protector)
signature = 89 25 ?? ?? ?? ?? E8 6A ?? 6A ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? E8 8B 44 24 ?? 0F AF 44 24 ?? 50 6A ?? FF 15 ?? ?? ?? ?? 50 FF 15 ?? ?? ?? ?? C3
ep_only = true
; format = pe

[DIE THEMEPAK [installer_Themepak.1]]
; src=DIE installer_Themepak.1 (installer)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 57 C7 45 ?? ?? ?? ?? ?? FF 75 ?? 64 FF 35 ?? ?? ?? ?? 64 89 25 ?? ?? ?? ?? 8D 45
ep_only = true
; format = pe

[DIE TInstall [installer_TInstall.1]]
; src=DIE installer_TInstall.1 (installer)
signature = 55 8B EC 83 C4 ?? 53 56 57 E8 ?? ?? ?? ?? E8 55 8B EC 53 56 57
ep_only = true
; format = pe

[DIE TPP Pack [packer_TPP_Pack.2]]
; src=DIE packer_TPP_Pack.2 (packer)
signature = E8 5D 81 ED ?? ?? ?? ?? 60 E8 58 83 C0 ?? FF E0
ep_only = true
; format = pe

[DIE TTP Pack [packer_TTP_Pack.2]]
; src=DIE packer_TTP_Pack.2 (packer)
signature = E8 00 00 00 00 5D 81 ED
ep_only = true
; format = pe

[DIE Tarma Installer [installer_Tarma_Installer.1]]
; src=DIE installer_Tarma_Installer.1 (installer)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 EC ?? 53 56 57 89 65 ?? E8
ep_only = true
; format = pe

[DIE Tarma Installer [installer_Tarma_Installer.1]]
; src=DIE installer_Tarma_Installer.1 (installer)
signature = 60 BE ?? ?? ?? ?? 8D BE ?? ?? ?? ?? 57 83 CD ?? EB
ep_only = true
; format = pe

[DIE Tarma Installer [installer_Tarma_Installer.1]]
; src=DIE installer_Tarma_Installer.1 (installer)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 33 DB 57 66 89 9D ?? ?? ?? ?? 89 5D ?? 89 5D ?? FF 15
ep_only = true
; format = pe

[DIE Tarma Installer [installer_Tarma_Installer.1]]
; src=DIE installer_Tarma_Installer.1 (installer)
signature = 48 89 5C 24 ?? 48 89 6C 24 ?? 48 89 74 24 ?? 57 48 81 EC ?? ?? ?? ?? 66 83 64 24 ?? ?? 33 F6 33 FF FF 15 ?? ?? ?? ?? 48 8D 8C 24 ?? ?? ?? ?? 8B D8 FF 15
ep_only = true
; format = pe

[DIE TheHypers protector.2.sg [TheHypers protector.2]]
; src=DIE TheHypers protector.2 ()
signature = 55 8B EC 83 EC 14 8B FC E8 5E E8 0D 00 00 00 6B 65 72 6E 65 6C 33 32 2E 64 6C 6C 00
ep_only = true
; format = pe

[DIE Themida/Winlicense [protector_Themida.2]]
; src=DIE protector_Themida.2 (protector)
signature = 48 83 EC 08 50 53 E8 01 00 00 00 CC 58 48 89 C3 48 FF C0 48 2D ?? ?? ?? ?? 48 2D ?? ?? ?? ?? 48 05 ?? ?? ?? ?? 80 3B CC 75 ?? C6 03 00
ep_only = true
; format = pe

[DIE Themida/Winlicense [protector_Themida.2]]
; src=DIE protector_Themida.2 (protector)
signature = B8 ?? ?? ?? ?? 60 0B C0 74 ?? E8 00 00 00 00 58 05 ?? 00 00 00 80 38 E9 75
ep_only = true
; format = pe

[DIE Themida/Winlicense [protector_Themida.2]]
; src=DIE protector_Themida.2 (protector)
signature = 55 8B EC 83 C4 D8 60 E8 00 00 00 00 5A 81 EA ?? ?? ?? ?? 8B DA C7 45 D8 00 00 00 00 8B 45 D8 40 89 45 D8 81 7D D8 80 00 00 00
ep_only = true
; format = pe

[DIE Themida/Winlicense [protector_Themida.2]]
; src=DIE protector_Themida.2 (protector)
signature = 8B C5 8B D4 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? 89 95 ?? ?? ?? ?? 89 B5 ?? ?? ?? ?? 89 85 ?? ?? ?? ?? 83 BD
ep_only = true
; format = pe

[DIE Themida/Winlicense [protector_Themida.2]]
; src=DIE protector_Themida.2 (protector)
signature = 51 B9 ?? ?? ?? ?? 85 C9 74 59 E9 83 EC ?? 50 53 ?? ?? ?? ?? ?? ?? 58 89 C3 40 2D ?? ?? ?? ?? 2D ?? ?? ?? ?? 05 ?? ?? ?? ?? 80 3B ?? 75 ?? C6 03 ?? BB ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 53 50
ep_only = true
; format = pe

[DIE Themida/Winlicense [protector_Themida.2]]
; src=DIE protector_Themida.2 (protector)
signature = 83 EC 04 50 53 E8 01 00 00 00 CC 58 89 C3 40 2D ?? ?? ?? ?? 2D ?? ?? ?? ?? 05 ?? ?? ?? ?? 80 3B CC 75 ?? C6 03 00
ep_only = true
; format = pe

[DIE Themida/Winlicense [protector_Themida.2]]
; src=DIE protector_Themida.2 (protector)
signature = E9 8B C5 8B D4 60 E8
ep_only = true
; format = pe

[DIE Themida/Winlicense [protector_Themida.2]]
; src=DIE protector_Themida.2 (protector)
signature = EB E9 E9 56 50 53 E8 58 89 C3 40 2D
ep_only = true
; format = pe

[DIE Thinstall (VMware ThinApp) [protector_Thinstall.2]]
; src=DIE protector_Thinstall.2 (protector)
signature = B8 EF BE AD DE 50 6A 00 FF 15 ?? ?? ?? ?? E9 ?? FF FF FF
ep_only = true
; format = pe

[DIE Thinstall (VMware ThinApp) [protector_Thinstall.2]]
; src=DIE protector_Thinstall.2 (protector)
signature = E8 00 00 00 00 58 BB ?? ?? 00 00 2B C3 50 68 ?? ?? ?? ?? 68 ?? ?? 00 00 68
ep_only = true
; format = pe

[DIE Thinstall (VMware ThinApp) [protector_Thinstall.2]]
; src=DIE protector_Thinstall.2 (protector)
signature = 9C 60 68 53 74 41 6C 68 54 68 49 6E E8 00 00 00 00 58 BB ?? ?? ?? ?? 2B C3 50 68
ep_only = true
; format = pe

[DIE Thinstall (VMware ThinApp) [protector_Thinstall.2]]
; src=DIE protector_Thinstall.2 (protector)
signature = B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 2B E0 8D 50 ?? 45 33 C0 33 C9 E8 ?? ?? ?? ?? 85 C0 75 ?? B9 ?? ?? ?? ?? FF 15
ep_only = true
; format = pe

[DIE Thinstall (VMware ThinApp) [protector_Thinstall.2]]
; src=DIE protector_Thinstall.2 (protector)
signature = 6A ?? 6A ?? 6A ?? E8 8B FF 55 8B EC 83 7D ?? ?? 75 ?? E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65
ep_only = true
; format = pe

[DIE Thinstall (VMware ThinApp) [protector_Thinstall.2]]
; src=DIE protector_Thinstall.2 (protector)
signature = 6A ?? 6A ?? 6A ?? E8 55 8B EC 83 7D ?? ?? 75 ?? E8 55 8B EC 83 EC ?? 83 65 ?? ?? 83 65 ?? ?? A1
ep_only = true
; format = pe

[DIE Thinstall.2.sg [Thinstall.2]]
; src=DIE Thinstall.2 ()
signature = 9C 60 68 53 74 41 6C 68 54 68 49 6E E8 00 00 00 00 58 BB 37 1F 00 00 2B C3 50 68
ep_only = true
; format = pe

[DIE Tiny C Compiler.4.sg [Tiny C Compiler.4]]
; src=DIE Tiny C Compiler.4 ()
signature = 55 48 89 E5 48 81 EC ?? ?? ?? ?? B8 ?? ?? ?? ?? 89 45 ?? B8 ?? ?? ?? ?? 49 89 C2 4C 89 D1 E8
ep_only = true
; format = pe

[DIE Tiny C Compiler.4.sg [Tiny C Compiler.4]]
; src=DIE Tiny C Compiler.4 ()
signature = 55 89 E5 81 EC ?? ?? ?? ?? 90 8D 45 ?? 50 E8 ?? ?? ?? ?? 83 C4 ?? B8 ?? ?? ?? ?? 89 45 ?? B8 ?? ?? ?? ?? 50 E8 ?? ?? ?? ?? 83 C4
ep_only = true
; format = pe

[DIE Tiny C [compiler_tcc.6]]
; src=DIE compiler_tcc.6 (compiler)
signature = 55 89 E5 81 EC ?? ?? ?? ?? 90 E8
ep_only = true
; format = pe

[DIE TinyCC [compiler_TinyCC.4]]
; src=DIE compiler_TinyCC.4 (compiler)
signature = F3 0F 1E FA 31 ED 49 89 D1 5E 48 89 E2 48 83 E4 F0 50 54
ep_only = true
; format = elf

[DIE TinyCC [compiler_TinyCC.4]]
; src=DIE compiler_TinyCC.4 (compiler)
signature = 55 48 89 E5 48 81 EC 10 00 00 00 B8 00 00 00 00 C9 C3 00 00 00 00
ep_only = true
; format = elf

[DIE TinyLoad [packer_TinyLoad.2]]
; src=DIE packer_TinyLoad.2 (packer)
signature = 55 48 89 E5 48 83 EC 30 C7 45 FC FF 00 00 00 48 8B 05 14 42 0D 00 C7 00 00 00 00 00 E8 0E 00 00 00 89 45 FC
ep_only = true
; format = pe

[DIE TinyLoad [packer_TinyLoad.2]]
; src=DIE packer_TinyLoad.2 (packer)
signature = 55 48 89 E5 48 83 EC 30 C7 45 FC FF 00 00 00 48 8B 05 B4 31 0D 00 C7 00 00 00 00 00 E8 0E 00 00 00 89 45 FC
ep_only = true
; format = pe

[DIE TinyLoad [packer_TinyLoad.2]]
; src=DIE packer_TinyLoad.2 (packer)
signature = 55 48 89 E5 48 83 EC 30 C7 45 FC FF 00 00 00 48 8B 05 34 52 0D 00 C7 00 00 00 00 00 E8 0E 00 00 00 89 45 FC
ep_only = true
; format = pe

[DIE TinyLoad [packer_TinyLoad.2]]
; src=DIE packer_TinyLoad.2 (packer)
signature = 55 48 89 E5 48 83 EC 30 C7 45 FC FF 00 00 00 48 8B 05 B4 53 0D 00 C7 00 00 00 00 00 E8 0E 00 00 00 89 45 FC
ep_only = true
; format = pe

[DIE TinyLoad [packer_TinyLoad.2]]
; src=DIE packer_TinyLoad.2 (packer)
signature = 55 48 89 E5 48 83 EC 30 C7 45 FC FF 00 00 00 48 8B 05 F4 63 0D 00 C7 00 00 00 00 00 E8 0E 00 00 00 89 45 FC
ep_only = true
; format = pe

[DIE TinyLoad [packer_TinyLoad.2]]
; src=DIE packer_TinyLoad.2 (packer)
signature = 55 48 89 E5 48 83 EC 30 C7 45 FC FF 00 00 00 48 8B 05 34 75 0D 00 C7 00 00 00 00 00 E8 0E 00 00 00 89 45 FC
ep_only = true
; format = pe

[DIE TinyLoad [packer_TinyLoad.2]]
; src=DIE packer_TinyLoad.2 (packer)
signature = 55 48 89 E5 48 83 EC 30 C7 45 FC FF 00 00 00 48 8B 05 D4 85 0D 00 C7 00 00 00 00 00 E8 0E 00 00 00 89 45 FC
ep_only = true
; format = pe

[DIE TinyLoad [packer_TinyLoad.2]]
; src=DIE packer_TinyLoad.2 (packer)
signature = 55 48 89 E5 48 83 EC 30 C7 45 FC FF 00 00 00 48 8B 05 B4 C5 0D 00 C7 00 00 00 00 00 E8 0E 00 00 00 89 45 FC
ep_only = true
; format = pe

[DIE TinyLoad [packer_TinyLoad.2]]
; src=DIE packer_TinyLoad.2 (packer)
signature = 55 48 89 E5 48 83 EC 30 C7 45 FC FF 00 00 00 48 8B 05 B4 E6 0D 00 C7 00 00 00 00 00 E8 0E 00 00 00 89 45 FC
ep_only = true
; format = pe

[DIE TinyLoad [packer_TinyLoad.2]]
; src=DIE packer_TinyLoad.2 (packer)
signature = 55 48 89 E5 48 83 EC 30 C7 45 FC FF 00 00 00 48 8B 05 94 E7 0D 00 C7 00 00 00 00 00 E8 0E 00 00 00 89 45 FC
ep_only = true
; format = pe

[DIE TinyLoad [packer_TinyLoad.2]]
; src=DIE packer_TinyLoad.2 (packer)
signature = 48 83 EC 28 48 8D 0D 35 87 0B 00 E8 50 93 01 00 45 31 C0 31 D2 31 C9 E8 64 93 01 00 45 31 C0
ep_only = true
; format = pe

[DIE TinyLoad [packer_TinyLoad.2]]
; src=DIE packer_TinyLoad.2 (packer)
signature = 55 48 89 E5 48 83 EC 30 C7 45 FC FF 00 00 00 48 8B 05 D4 39 0E 00 C7 00 00 00 00 00 E8 0E 00 00 00 89 45 FC
ep_only = true
; format = pe

[DIE TriProt [cryptor_TriProt.2]]
; src=DIE cryptor_TriProt.2 (cryptor)
signature = E8 0B 03 00 00 E9 06 FE FF FF CC CC CC CC CC CC
ep_only = true
; format = pe

[DIE TrueCrypt or VeraCrypt installer [installer_TrueCrypt-VeraCrypt_installer.1]]
; src=DIE installer_TrueCrypt-VeraCrypt_installer.1 (installer)
signature = 55 8B EC 83 EC 0C 56
ep_only = true
; format = pe

[DIE UPX Inliner [tool_UPX_Inliner.2]]
; src=DIE tool_UPX_Inliner.2 (tool)
signature = 9C 60 E8 00 00 00 00 5D B8 ?? ?? ?? ?? 2D ?? ?? ?? ?? 2B E8 8D B5 D5 FE FF FF 8B 06 83 F8 00 74 11
ep_only = true
; format = pe

[DIE UPX Scrambler [tool_UPX_Scrambler.2]]
; src=DIE tool_UPX_Scrambler.2 (tool)
signature = 66 C7 05 ?? ?? ?? ?? 75 07 E9 ?? FE FF FF 00
ep_only = true
; format = pe

[DIE UPX Scrambler [tool_UPX_Scrambler.2]]
; src=DIE tool_UPX_Scrambler.2 (tool)
signature = 90 61 BE ?? ?? ?? ?? 8D BE ?? ?? ?? ?? C7 87 ?? ?? ?? ?? ?? ?? ?? ?? 57 83 CD FF
ep_only = true
; format = pe

[DIE UPX [packer_UPX.2]]
; src=DIE packer_UPX.2 (packer)
signature = 60 E8 00 00 00 00 58 83 E8 ?? 50 8D B8 ?? ?? ?? ?? 57 8D B0 ?? ?? ?? ?? 83 CD ?? 31 DB 90 90 90 90 01 DB 75
ep_only = true
; format = pe

[DIE UPX [packer_UPX.2]]
; src=DIE packer_UPX.2 (packer)
signature = E8 ?? ?? ?? ?? EB 0E 5A 58 59 97 60 8A 54 24 20 E9 ?? ?? ?? ?? 60
ep_only = true
; format = elf

[DIE UPX lock [tool_UPX_lock.2]]
; src=DIE tool_UPX_lock.2 (tool)
signature = 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? 60 E8 2B 03 00 00
ep_only = true
; format = pe

[DIE UPX shit [tool_UPX_shit.2]]
; src=DIE tool_UPX_shit.2 (tool)
signature = E8 00 00 00 00 5E 83 C6 14 AD 89 C7 AD 89 C1 AD 30 07 47 E2 FB AD FF E0 C3
ep_only = true
; format = pe

[DIE UPolyX [protector_UPolyX.2]]
; src=DIE protector_UPolyX.2 (protector)
signature = 55 8B EC ?? 00 BD 46 00 8B ?? B9 ?? 00 00 00 80 ?? ?? 51
ep_only = true
; format = pe

[DIE UPolyX [protector_UPolyX.2]]
; src=DIE protector_UPolyX.2 (protector)
signature = BB ?? ?? ?? ?? 83 EC 04 89 1C 24 ?? B9 ?? 00 00 00 80 33
ep_only = true
; format = pe

[DIE UPolyX [protector_UPolyX.2]]
; src=DIE protector_UPolyX.2 (protector)
signature = E8 00 00 00 00 59 83 C1 07 51 C3 C3
ep_only = true
; format = pe

[DIE Uchiha [packer_Uchiha.2]]
; src=DIE packer_Uchiha.2 (packer)
signature = 90 90 90 68 00 70 40 00 90 90 90 68 00 10 40 00
ep_only = true
; format = pe

[DIE UltraPro [protector_UltraPro.2]]
; src=DIE protector_UltraPro.2 (protector)
signature = 83 EC 04 C7 04 24 00 ?? ?? ?? C3 00 ?? ?? 00 00 00 00 00 00 00 00 00 00 00 00 ?? ?? 00 10 00 00 00 02 00 00 01
ep_only = true
; format = pe

[DIE Unknown cryptor [cryptors_1.2]]
; src=DIE cryptors_1.2 (cryptor)
signature = BB ?? ?? ?? ?? 8B 33 8B 4B ?? B8 ?? ?? ?? ?? EB 31 06 49 75 ?? 83 C3 ?? 83 3B ?? 75 ?? EB 9B
ep_only = true
; format = pe

[DIE Unknown malware cryptor [cryptor_unknown_malware_cryptor.2]]
; src=DIE cryptor_unknown_malware_cryptor.2 (cryptor)
signature = 51 57 8B CF 47 FC 5F 59 55 EB
ep_only = true
; format = pe

[DIE Unknown malware cryptor [cryptor_unknown_malware_cryptor.2]]
; src=DIE cryptor_unknown_malware_cryptor.2 (cryptor)
signature = 55 8B EC 81 C4 ?? ?? ?? ?? 56 57 53 50 8D 84 24 ?? ?? ?? ?? FF 15
ep_only = true
; format = pe

[DIE Unknown malware cryptor [cryptor_unknown_malware_cryptor.2]]
; src=DIE cryptor_unknown_malware_cryptor.2 (cryptor)
signature = 83 3D ?? ?? ?? ?? ?? E9 0F 85 ?? ?? ?? ?? 50 58 80 7C
ep_only = true
; format = pe

[DIE Unknown malware cryptor [cryptor_unknown_malware_cryptor.2]]
; src=DIE cryptor_unknown_malware_cryptor.2 (cryptor)
signature = 83 3D ?? ?? ?? ?? ?? 75 FF 35 ?? ?? ?? ?? E8 55 8B EC 81 EC
ep_only = true
; format = pe

[DIE UnoPiX [tool_UnoPiX.2]]
; src=DIE tool_UnoPiX.2 (tool)
signature = 60 E8 07 00 00 00 61 68 ?? ?? ?? ?? C3 83 04 24 18 C3
ep_only = true
; format = pe

[DIE VBox [protector_VBox.2]]
; src=DIE protector_VBox.2 (protector)
signature = FF 74 24 ?? FF 74 24 ?? FF 74 24 ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? FF 15
ep_only = true
; format = pe

[DIE VBox.2.sg [VBox.2]]
; src=DIE VBox.2 ()
signature = FF 74 24 ?? FF 74 24 ?? FF 74 24 ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 68 ?? ?? ?? ?? FF D0 C2
ep_only = true
; format = pe

[DIE VMProtect [protector_VMProtect.2]]
; src=DIE protector_VMProtect.2 (protector)
signature = 54 C7 04 24 ?? ?? ?? ?? 9C 60 C7 44 24 ?? ?? ?? ?? ?? C6 44 24 ?? ?? 88 74 24 ?? 60
ep_only = true
; format = pe

[DIE VMProtect [protector_VMProtect.2]]
; src=DIE protector_VMProtect.2 (protector)
signature = E8 E9 88 04 24 88 1C 24 C7 04 24 ?? ?? ?? ?? 9C E8
ep_only = true
; format = pe

[DIE VMProtect [protector_VMProtect.2]]
; src=DIE protector_VMProtect.2 (protector)
signature = 9C E8 E8 C7 44 24 ?? ?? ?? ?? ?? E9 E8 C7 44 24 ?? ?? ?? ?? ?? 52 60 68
ep_only = true
; format = pe

[DIE VMProtect [protector_VMProtect.2]]
; src=DIE protector_VMProtect.2 (protector)
signature = 9C 9C C7 44 24 ?? ?? ?? ?? ?? 9C C7 44 24 ?? ?? ?? ?? ?? 9C 52 8D 64 24 ?? E9
ep_only = true
; format = pe

[DIE VMProtect [protector_VMProtect.2]]
; src=DIE protector_VMProtect.2 (protector)
signature = 68 ?? ?? ?? ?? E8 41 57 41 50 44 8A C3 50 41 0F 96 C0 57 41 51 48 C7 C7
ep_only = true
; format = pe

[DIE VMWare [installer_VMWare.1]]
; src=DIE installer_VMWare.1 (installer)
signature = E8 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? 3B C7 BB ?? ?? ?? ?? 74 ?? 85 C3 74 ?? F7 D0
ep_only = true
; format = pe

[DIE VMWare [installer_VMWare.1]]
; src=DIE installer_VMWare.1 (installer)
signature = 48 83 EC ?? E8 48 89 5C 24 ?? 57 48 83 EC ?? 48 8B 05 ?? ?? ?? ?? 48 83 64 24 ?? ?? 48 BF ?? ?? ?? ?? ?? ?? ?? ?? 48 3B C7 74 ?? 48 F7 D0
ep_only = true
; format = pe

[DIE VPacker [packer_VPacker.2]]
; src=DIE packer_VPacker.2 (packer)
signature = 60 E8 55 8B EC 83 C4 ?? 53 56 57 8B 45 ?? 83 C0 ?? 8B 00 89 45 ?? 83 7D ?? ?? 75 ?? E8 ?? ?? ?? ?? 89 45 ?? E8 ?? ?? ?? ?? 8B 10
ep_only = true
; format = pe

[DIE Virogen Crypt [cryptor_Virogen_Crypt.2]]
; src=DIE cryptor_Virogen_Crypt.2 (cryptor)
signature = 9C 55 E8 E8 00 00 00 00 8B 2C 24 81 ED ?? ?? ?? ?? 83 C4 ?? C3
ep_only = true
; format = pe

[DIE Virtual Pascal [compiler_Virtual_Pascal.4]]
; src=DIE compiler_Virtual_Pascal.4 (compiler)
signature = B9 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8 83 EC ?? FC 51 E8
ep_only = true
; format = pe

[DIE Visual Prolog [compiler_Visual_Prolog.4]]
; src=DIE compiler_Visual_Prolog.4 (compiler)
signature = 55 8B EC 57 DB E3 D9 2D ?? ?? ?? ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 83 25 ?? ?? ?? ?? ?? 75 ?? 6A ?? EB ?? 33 C0 66 A1 ?? ?? ?? ?? 50 E8 ?? ?? ?? ?? 80 38
ep_only = true
; format = pe

[DIE Visual Protect [protector_Visual_Protect.2]]
; src=DIE protector_Visual_Protect.2 (protector)
signature = 55 8B EC 51 53 56 57 C7 05 ?? ?? ?? ?? ?? ?? ?? ?? 68 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? A3 ?? ?? ?? ?? 68
ep_only = true
; format = pe

[DIE Visual Protect [protector_Visual_Protect.2]]
; src=DIE protector_Visual_Protect.2 (protector)
signature = 55 8B EC 51 53 56 57 83 25 ?? ?? ?? ?? ?? 68 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? A3 ?? ?? ?? ?? 68
ep_only = true
; format = pe

[DIE Visual Protect [protector_Visual_Protect.2]]
; src=DIE protector_Visual_Protect.2 (protector)
signature = 8B 44 24 ?? 83 F8 ?? 75 ?? A3 ?? ?? ?? ?? 8B 44 24 ?? 50 A3 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE WWPACK.2.sg [WWPACK.2]]
; src=DIE WWPACK.2 ()
signature = 53 55 8B E8 33 DB EB 60 5C 72 5C 6E 5C 72 5C 6E 57 57 50 61 63 6B 33 32
ep_only = true
; format = pe

[DIE WWPack32 [packer_WWPack32.2]]
; src=DIE packer_WWPack32.2 (packer)
signature = 53 55 8B E8 33 DB EB E8 00 00 00 00 5D 3E 80 7D ?? ?? 0F 84 ?? ?? ?? ?? 60 83 ED ?? 33 C0 33 C9
ep_only = true
; format = pe

[DIE WWPack32 [packer_WWPack32.2]]
; src=DIE packer_WWPack32.2 (packer)
signature = 53 55 8B E8 33 DB EB E8 00 00 00 00 58 2D ?? ?? ?? ?? 8B E8 50
ep_only = true
; format = pe

[DIE WWPack32 [packer_WWPack32.2]]
; src=DIE packer_WWPack32.2 (packer)
signature = 53 55 50 8B E8 33 DB EB E8 00 00 00 00 58 2D ?? ?? ?? ?? 8B E8 50
ep_only = true
; format = pe

[DIE Watcom C/C++ [compiler_Watcom.6]]
; src=DIE compiler_Watcom.6 (compiler)
signature = E9 53 51 52 55 89 E5 83 EC ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? A1 ?? ?? ?? ?? 83 C0 ?? 24 ?? 31 D2 29 C4 89 E1 8B 1D
ep_only = true
; format = pe

[DIE Watcom C/C++ [compiler_Watcom.6]]
; src=DIE compiler_Watcom.6 (compiler)
signature = E9 53 56 57 55 8B 7C 24 ?? 8B 74 24 ?? 8B 6C 24 ?? 83 FE ?? 0F 87 ?? ?? ?? ?? 89 F0 2E FF
ep_only = true
; format = pe

[DIE Watcom C/C++ [compiler_Watcom.6]]
; src=DIE compiler_Watcom.6 (compiler)
signature = E9 53 56 57 55 8B 74 24 ?? 8B 7C 24 ?? 8B 6C 24 ?? 83 FF ?? 0F 87 ?? ?? ?? ?? 89 F8 2E FF
ep_only = true
; format = pe

[DIE Watcom C/C++ [compiler_Watcom.6]]
; src=DIE compiler_Watcom.6 (compiler)
signature = E9 53 55 89 E5 83 EC ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? A1 ?? ?? ?? ?? 83 C0 ?? 24 ?? 29 C4 89 E3 8B 15
ep_only = true
; format = pe

[DIE Watcom C/C++ [compiler_Watcom.6]]
; src=DIE compiler_Watcom.6 (compiler)
signature = E9 53 51 52 56 57 83 EC ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 89 44 24 ?? 8D 44 24 ?? 31 DB E8
ep_only = true
; format = pe

[DIE Watcom C/C++ [compiler_Watcom.6]]
; src=DIE compiler_Watcom.6 (compiler)
signature = E9 53 56 57 55 8B 74 24 ?? 8B 7C 24 ?? 8B 6C 24 ?? 83 FF ?? 0F 87 ?? ?? ?? ?? 2E FF
ep_only = true
; format = pe

[DIE Watcom C/C++ [compiler_Watcom.6]]
; src=DIE compiler_Watcom.6 (compiler)
signature = C7 05 ?? ?? ?? ?? ?? ?? ?? ?? E9 53 51 52 55 89 E5 83 EC ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? A1 ?? ?? ?? ?? 83 C0 ?? 24 ?? 31 D2 29 C4 89 E1
ep_only = true
; format = pe

[DIE Watcom [compiler_Watcom.4]]
; src=DIE compiler_Watcom.4 (compiler)
signature = 33 ED 89 25 ?? ?? ?? ?? 59 8B F4 8D 44 ?? ?? 50 56 51 E8
ep_only = true
; format = elf

[DIE WiX Toolset Installer [installer_WiX_Toolset_installer.1]]
; src=DIE installer_WiX_Toolset_installer.1 (installer)
signature = E8 55 8B EC 83 EC ?? 83 65 ?? ?? 83 65 ?? ?? A1 ?? ?? ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B C7 74 ?? 85 C6 74 ?? F7
ep_only = true
; format = pe

[DIE WinIMP [sfx_WinIMP.1]]
; src=DIE sfx_WinIMP.1 (sfx)
signature = 51 52 6A ?? 2E FF 15 ?? ?? ?? ?? 50 6A ?? 6A ?? 2E FF 15 ?? ?? ?? ?? 50 E8 ?? ?? ?? ?? 50 2E FF 15 ?? ?? ?? ?? 5A 59 C3
ep_only = true
; format = pe

[DIE WinImage [sfx_WinImage.1]]
; src=DIE sfx_WinImage.1 (sfx)
signature = 64 A1 ?? ?? ?? ?? 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 50 A1 ?? ?? ?? ?? 64 89 25 ?? ?? ?? ?? 8B 0D ?? ?? ?? ?? 83 EC ?? 89 01 8B 15
ep_only = true
; format = pe

[DIE WinKript [protector_WinKript.2]]
; src=DIE protector_WinKript.2 (protector)
signature = 33 C0 8B B8 ?? ?? ?? ?? 8B 90 ?? ?? ?? ?? 85 FF 74 ?? 33 C9 50 EB ?? 8A 04 39 C0 C8 ?? 34 ?? 88 04 39 41 3B CA 72 ?? 58
ep_only = true
; format = pe

[DIE WinPatch Apply Program by Artistry, Inc. [sfx_WinPatch.1]]
; src=DIE sfx_WinPatch.1 (sfx)
signature = 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 ?? ?? ?? ?? 50 64 89 25 ?? ?? ?? ?? 83 ?? ?? 53 56 57
ep_only = true
; format = pe

[DIE WinRAR Installer [installer_WinRAR_Installer.1]]
; src=DIE installer_WinRAR_Installer.1 (installer)
signature = E8 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? 53
ep_only = true
; format = pe

[DIE WinRAR Installer [installer_WinRAR_Installer.1]]
; src=DIE installer_WinRAR_Installer.1 (installer)
signature = A1 ?? ?? ?? ?? C1 E0 ?? A3 ?? ?? ?? ?? 57 51 33 C0 BF ?? ?? ?? ?? B9 ?? ?? ?? ?? 3B CF 76 ?? 2B CF FC F3 AA 59 5F
ep_only = true
; format = pe

[DIE WinRAR Installer [installer_WinRAR_Installer.1]]
; src=DIE installer_WinRAR_Installer.1 (installer)
signature = E8 55 8B EC 83 EC ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 59 59 89 45 ?? 83 7D
ep_only = true
; format = pe

[DIE WinRAR Installer [installer_WinRAR_Installer.1]]
; src=DIE installer_WinRAR_Installer.1 (installer)
signature = 48 83 EC ?? E8 48 89 5C 24 ?? 55 48 8B EC 48 83 EC ?? 48 83 65 ?? ?? 48 BB ?? ?? ?? ?? ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 3B C3 75
ep_only = true
; format = pe

[DIE WinRAR [sfx_WinRAR.1]]
; src=DIE sfx_WinRAR.1 (sfx)
signature = E8 53 BB ?? ?? ?? ?? E8 ?? ?? ?? ?? 85 C0 74 ?? 33 D2 8A 10 83 FA ?? 75 ?? 40 EB
ep_only = true
; format = pe

[DIE WinZip [sfx_WinZip.1]]
; src=DIE sfx_WinZip.1 (sfx)
signature = FF 15 ?? ?? ?? ?? B1 ?? 38 08 74 ?? B1 ?? 40 80 ?? ?? 74 ?? 38 08 74 ?? 40 80 ?? ?? 75 ?? 80 ?? ?? 74 ?? 40 33
ep_only = true
; format = pe

[DIE WinZip [sfx_WinZip.1]]
; src=DIE sfx_WinZip.1 (sfx)
signature = 53 FF 15 ?? ?? ?? ?? B3 ?? 38 ?? 74 ?? 80 C3 ?? 40 33 D2 8A 08 3A CA 74 ?? 3A CB 74 ?? 40 8A 08 3A CA 75
ep_only = true
; format = pe

[DIE WinZip [sfx_WinZip.1]]
; src=DIE sfx_WinZip.1 (sfx)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 8A 48 01 40 33 D2 3A CA 74 0A 3A CB 74 06 8A 48 01
ep_only = true
; format = pe

[DIE WinZip [sfx_WinZip.1]]
; src=DIE sfx_WinZip.1 (sfx)
signature = 53 FF 15 ?? ?? ?? ?? B3 ?? 38 ?? 74 ?? 80 C3 ?? 8A 48 ?? 40 33 D2 3A CA 74 ?? 3A CB 74 ?? 8A 48 ?? 40
ep_only = true
; format = pe

[DIE Winamp Installer [installer_Winamp_Installer.1]]
; src=DIE installer_Winamp_Installer.1 (installer)
signature = 81 EC ?? ?? ?? ?? A1 ?? ?? ?? ?? 8B 0D ?? ?? ?? ?? 8B 15 ?? ?? ?? ?? 53 89 44 24 ?? A1 ?? ?? ?? ?? 89 4C 24 ?? 8A 0D ?? ?? ?? ?? 55 56 57 89 44 24 ?? 88 4C 24 ?? B9
ep_only = true
; format = pe

[DIE Wind of Crypt [protector_Wind_of_Crypt.2]]
; src=DIE protector_Wind_of_Crypt.2 (protector)
signature = 55 8B EC 83 C4 EC 53 ?? ?? ?? ?? 89 45 EC B8 ?? ?? ?? ?? E8 28 EA FF FF 33 C0 55 68
ep_only = true
; format = pe

[DIE Windows PE Packer by Chenzs108 [packer_Windows_PE_Packer_by_Chenzs108.2]]
; src=DIE packer_Windows_PE_Packer_by_Chenzs108.2 (packer)
signature = 60 E8 E1 00 00 00 2E 00 02 00 00 00 00 00 00
ep_only = true
; format = pe

[DIE Wise Installer [installer_Wise_Installer.1]]
; src=DIE installer_Wise_Installer.1 (installer)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 57 6A ?? FF 15 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 8B F0 89 75 ?? 8A 06 3C ?? 0F 85 ?? ?? ?? ?? 8A 46 ?? 46
ep_only = true
; format = pe

[DIE Wise Installer [installer_Wise_Installer.1]]
; src=DIE installer_Wise_Installer.1 (installer)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 57 6A ?? 5E 6A ?? 89 75 ?? FF 15 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 8B F8 89 7D ?? 8A 07 3C ?? 0F 85 ?? ?? ?? ?? 8A 47 ?? 47
ep_only = true
; format = pe

[DIE Wise Installer [installer_Wise_Installer.1]]
; src=DIE installer_Wise_Installer.1 (installer)
signature = 81 EC ?? ?? ?? ?? 53 55 56 57 6A ?? FF 15 ?? ?? ?? ?? 33 DB 89 5C 24 ?? 89 5C 24 ?? 89 5C 24 ?? 89 5C 24 ?? 89 5C 24 ?? FF 15 ?? ?? ?? ?? 8A 08 89 44 24
ep_only = true
; format = pe

[DIE Wise Installer [installer_Wise_Installer.1]]
; src=DIE installer_Wise_Installer.1 (installer)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 57 33 F6 46 6A ?? 89 75 ?? FF 15 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 8B F8 8A 07
ep_only = true
; format = pe

[DIE Wise Installer [installer_Wise_Installer.1]]
; src=DIE installer_Wise_Installer.1 (installer)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 8D 85 ?? ?? ?? ?? 56 33 DB 57 BE ?? ?? ?? ?? 56 50 53 FF 15 ?? ?? ?? ?? 56 8D 85 ?? ?? ?? ?? 50 50 FF 15 ?? ?? ?? ?? 53 8D 8D ?? ?? ?? ?? 53 6A ?? 53 6A ?? 68 ?? ?? ?? ?? 51 FF 15
ep_only = true
; format = pe

[DIE Wise Installer [installer_Wise_Installer.1]]
; src=DIE installer_Wise_Installer.1 (installer)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 8D 85 ?? ?? ?? ?? 56 57 33 F6
ep_only = true
; format = pe

[DIE Wise Installer [installer_Wise_Installer.1]]
; src=DIE installer_Wise_Installer.1 (installer)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 BE ?? ?? ?? ?? 57 8D 85 ?? ?? ?? ?? 56 33 DB 50 53
ep_only = true
; format = pe

[DIE Wise Installer.1.sg [Wise Installer.1]]
; src=DIE Wise Installer.1 ()
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 8D 85 ?? ?? ?? ?? 56 57 33 F6 68 ?? ?? ?? ?? 50 56 FF 15 ?? ?? ?? ?? 68 ?? ?? ?? ?? 8D 8D ?? ?? ?? ?? 51 51 FF 15 ?? ?? ?? ?? 56 8D 8D ?? ?? ?? ?? 56 8B 3D ?? ?? ?? ?? 6A ?? 56 6A ?? 68
ep_only = true
; format = pe

[DIE XCR [protector_XCR.2]]
; src=DIE protector_XCR.2 (protector)
signature = 93 71 ?? EB EB 8B D8 78 EB 9C 33 C0 EB 74 EB 60 79 ?? EB E8 83 C4 ?? E8 8D 05 ?? ?? ?? ?? EB 5D 85 ED 75
ep_only = true
; format = pe

[DIE XComp [packer_XComp.2]]
; src=DIE packer_XComp.2 (packer)
signature = 68 ?? ?? ?? ?? 9C 60 E8 E8 5B 5D 83 3B 00
ep_only = true
; format = pe

[DIE XOR_Crypter [cryptor_XOR_Crypter.2]]
; src=DIE cryptor_XOR_Crypter.2 (cryptor)
signature = E9 0E D0 00 00 E9 09 45 00 00 E9 64 F6 00 00 E9 BF BD 00 00 E9 1A 68 00 00 E9 75 86 00 00 E9 20 B6 00 00 E9 5B 37 00 00
ep_only = true
; format = pe

[DIE Xanthorox-OFCrypt [cryptor_Xanthorox-OFCrypt.2]]
; src=DIE cryptor_Xanthorox-OFCrypt.2 (cryptor)
signature = 48 83 EC 28 E8 73 02 00 00 48 83 C4 28 E9 7A FE FF FF CC CC 48 83 EC 48 48 8D 4C 24 20
ep_only = true
; format = pe

[DIE Xenolith [packer_Xenolith.2]]
; src=DIE packer_Xenolith.2 (packer)
signature = 45 31 C9 41 BA ?? ?? ?? ?? 41 BB ?? ?? ?? ?? 41 81 F2 ?? ?? ?? ?? 41 81 F3 ?? ?? ?? ?? 53 55 56
ep_only = true
; format = pe

[DIE Xoreax Installer [installer_Xoreax_installer.1]]
; src=DIE installer_Xoreax_installer.1 (installer)
signature = 55 8B EC B9 ?? ?? ?? ?? 6A ?? 6A ?? 49 75 ?? 51 53 56 57 B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 55
ep_only = true
; format = pe

[DIE Xtreamlok (SoftWrap) [protector_Xtreamlok.2]]
; src=DIE protector_Xtreamlok.2 (protector)
signature = 90 90 EB 52 53 51 56 57 55 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? E8 6A ?? E9
ep_only = true
; format = pe

[DIE Xtreamlok (SoftWrap) [protector_Xtreamlok.2]]
; src=DIE protector_Xtreamlok.2 (protector)
signature = 90 EB 52 53 51 56 57 55 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? E8 6A ?? E9
ep_only = true
; format = pe

[DIE Xtreamlok (SoftWrap) [protector_Xtreamlok.2]]
; src=DIE protector_Xtreamlok.2 (protector)
signature = 90 90 90 EB 52 53 51 56 57 55 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? E8 6A ?? E9
ep_only = true
; format = pe

[DIE Xtreamlok (SoftWrap) [protector_Xtreamlok.2]]
; src=DIE protector_Xtreamlok.2 (protector)
signature = EB 52 53 51 56 57 55 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? E8 6A ?? E9
ep_only = true
; format = pe

[DIE Xtreme-Protector [protector_Xtreme-Protector.2]]
; src=DIE protector_Xtreme-Protector.2 (protector)
signature = B8 ?? ?? ?? ?? B9 ?? ?? ?? ?? 50 51 E8 05 00 00 00 E9 4A 01 00 00 60 8B 74 24 24 8B 7C 24 28 FC B2 80 8A 06 46 88 07 47 BB 02 00 00 00
ep_only = true
; format = pe

[DIE Xtreme-Protector.2.sg [Xtreme-Protector.2]]
; src=DIE Xtreme-Protector.2 ()
signature = B8 ?? ?? ?? ?? B9 ?? ?? ?? ?? 50 51 E8 05 00 00 00 E9 4A 01 00 00 60 8B 74 24 24 8B 7C 24 28 FC B2 80 8A 06 46 88 07 47 BB 02 00 00
ep_only = true
; format = pe

[DIE Yoda's Crypter [cryptor_Yodas_Crypter.2]]
; src=DIE cryptor_Yodas_Crypter.2 (cryptor)
signature = 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? E8 A1 00 00 00 E8 D1 00 00 00 E8 85 01 00 00 F7 85
ep_only = true
; format = pe

[DIE Yoda's Crypter [cryptor_Yodas_Crypter.2]]
; src=DIE cryptor_Yodas_Crypter.2 (cryptor)
signature = 60 E8 00 00 00 00 5D 81 ED ?? ?? ?? ?? B9 ?? ?? 00 00 8D BD ?? ?? ?? ?? 8B F7
ep_only = true
; format = pe

[DIE Yoda's Crypter [cryptor_Yodas_Crypter.2]]
; src=DIE cryptor_Yodas_Crypter.2 (cryptor)
signature = 55 8B EC 53 56 57 60 E8 00 00 00 00 5D 81 ED
ep_only = true
; format = pe

[DIE Yoda's Crypter [cryptor_Yodas_Crypter.2]]
; src=DIE cryptor_Yodas_Crypter.2 (cryptor)
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? E8 03 00 00 00 EB 01
ep_only = true
; format = pe

[DIE Yoda's Crypter [cryptor_Yodas_Crypter.2]]
; src=DIE cryptor_Yodas_Crypter.2 (cryptor)
signature = 55 8B EC 81 EC C0 00 00 00 53 56 57 8D BD 40 FF FF FF B9 30 00 00 00 B8 CC CC CC CC F3 AB 60
ep_only = true
; format = pe

[DIE Yoda's Protector [protector_Yodas_Protector.2]]
; src=DIE protector_Yodas_Protector.2 (protector)
signature = 55 8B EC 53 56 57 E8 E8 33 C0 64 FF 30 64 89 20 CC C3
ep_only = true
; format = pe

[DIE Yugami [packer_Yugami.2]]
; src=DIE packer_Yugami.2 (packer)
signature = 48 83 EC 28 E8 B7 02 00 00 48 83 C4 28 E9 6E FE FF FF CC CC CC CC
ep_only = true
; format = pe

[DIE Yummy Game SoftwareShield [protector_Yummy_Game_SoftwareShield.2]]
; src=DIE protector_Yummy_Game_SoftwareShield.2 (protector)
signature = 31 C0 E9 B9 FF FF FF C3
ep_only = true
; format = pe

[DIE Zip SFX [sfx_Zip_SFX.2]]
; src=DIE sfx_Zip_SFX.2 (sfx)
signature = 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 E8
ep_only = true
; format = pe

[DIE Zip SFX [sfx_Zip_SFX.2]]
; src=DIE sfx_Zip_SFX.2 (sfx)
signature = E8 8B FF 55 8B EC 83 EC ?? A1 ?? ?? ?? ?? 83 65 ?? ?? 83 65 ?? ?? 53 57 BF ?? ?? ?? ?? BB
ep_only = true
; format = pe

[DIE Zip SFX [sfx_Zip_SFX.2]]
; src=DIE sfx_Zip_SFX.2 (sfx)
signature = E8 55 8B EC 83 C4 ?? B8 ?? ?? ?? ?? 53 BB ?? ?? ?? ?? 56 E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B F0
ep_only = true
; format = pe

[DIE Zip SFX [sfx_Zip_SFX.2]]
; src=DIE sfx_Zip_SFX.2 (sfx)
signature = 55 8B EC 83 C4 ?? 53 56 E8 E8 ?? ?? ?? ?? 6A ?? E8 ?? ?? ?? ?? 89 05 ?? ?? ?? ?? E8 ?? ?? ?? ?? 89 05
ep_only = true
; format = pe

[DIE Zip SFX [sfx_Zip_SFX.2]]
; src=DIE sfx_Zip_SFX.2 (sfx)
signature = 55 8B EC B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 53 56 BE ?? ?? ?? ?? 57 8D 45 ?? 56 33 DB 50 53 FF 15 ?? ?? ?? ?? 85 C0 0F 84
ep_only = true
; format = pe

[DIE Zip SFX [sfx_Zip_SFX.2]]
; src=DIE sfx_Zip_SFX.2 (sfx)
signature = 83 EC ?? 56 57 FF 15 ?? ?? ?? ?? 8B F0 8D 44 24 ?? 50 C7 44 24 ?? ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 8A 06 8B 3D ?? ?? ?? ?? 3C ?? 75 ?? 56 FF D7
ep_only = true
; format = pe

[DIE Zip SFX [sfx_Zip_SFX.2]]
; src=DIE sfx_Zip_SFX.2 (sfx)
signature = 55 8B EC 83 EC ?? 56 57 33 FF FF 15 ?? ?? ?? ?? 8B F0 89 7D ?? 8D 45 ?? 50 FF 15 ?? ?? ?? ?? 8A 06 3C ?? 75 ?? 56 FF 15
ep_only = true
; format = pe

[DIE Zip SFX [sfx_Zip_SFX.2]]
; src=DIE sfx_Zip_SFX.2 (sfx)
signature = 55 8B EC 83 EC ?? 56 FF 15 ?? ?? ?? ?? 8B F0 8A 00 3C ?? 75 ?? 84 C0 74 ?? 80 3E ?? 74 ?? 46 80 3E ?? 75 ?? 80 3E ?? 75 ?? 46 EB
ep_only = true
; format = pe

[DIE Zip SFX [sfx_Zip_SFX.2]]
; src=DIE sfx_Zip_SFX.2 (sfx)
signature = 6A ?? 33 C0 50 50 50 FF 15 ?? ?? ?? ?? 50 E8 55 B8 ?? ?? ?? ?? 8B EC E8 ?? ?? ?? ?? 53 B9 ?? ?? ?? ?? 56 57 BE
ep_only = true
; format = pe

[DIE ZipCentral SFX-32 [sfx_ZipCentral_SFX.1]]
; src=DIE sfx_ZipCentral_SFX.1 (sfx)
signature = 55 8B EC 83 C4 ?? 33 C0 89 ?? ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 55 68 ?? ?? ?? ?? 64 ?? ?? 64 ?? ?? 6A
ep_only = true
; format = pe

[DIE Zprotect [protector_Zprotect.2]]
; src=DIE protector_Zprotect.2 (protector)
signature = E8 87 ?? 24 8D ?? ?? ?? ?? ?? 87 ?? 24 E9 60 E9 54 E9
ep_only = true
; format = pe

[DIE Zprotect [protector_Zprotect.2]]
; src=DIE protector_Zprotect.2 (protector)
signature = E8 87 ?? 24 8D ?? ?? ?? ?? ?? 87 ?? 24 E9
ep_only = true
; format = pe

[DIE Zprotect [protector_Zprotect.2]]
; src=DIE protector_Zprotect.2 (protector)
signature = E9 E8 87 ?? 24 8D ?? ?? ?? ?? ?? 87 ?? 24 E9
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 55 8B EC 51 C7 45 FC 01 00 00 00 83 7D 0C 00 75 10 83 3D
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 55 8B EC 53 8B 5D 08 56 8B 75 0C 57 8B 7D 10 85 F6 75 09 83 3D
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 55 8B EC 6A FF 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 64 89 25 00 00 00 00 83
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 6A 0C 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 C0 40 89 45 E4 8B 75 0C 33 FF 3B F7 75 0C 39 3D
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 6A ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 66 81 3D
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 6A ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? BF 94 00 00 00 8B C7 E8
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 8B FF 55 8B EC 83 7D 0C 01 75 05 E8
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 8B FF 55 8B EC E8 ?? ?? ?? 00 E8 ?? ?? ?? 00 5D C3
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? E8 8B FF 55 8B EC 83 EC 10
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = E8 ?? ?? ?? 00 E9 6A ?? 68 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 56 E8 ?? ?? ?? ?? 8B F0 E8 ?? ?? ?? ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 6A ?? 68 ?? ?? ?? ?? 56 E8
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 55 8B EC 83 EC 44 56 FF 15 ?? ?? ?? ?? 8B F0 8A 06 3C 22
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 55 8B EC 83 EC 24 53 56 57 89 65 F8
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 48 83 EC 28 85 D2 48 89 5C 24 30 48 89 6C 24 38 48 89 74 24 40 8B DA 48 8B E9 49 8B F0 75 1E 39 15
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 48 83 EC 58 48 89 5C 24 70 48 89 7C 24 78 66 81 3D
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 48 83 EC 38 48 89 5C 24 50 48 89 7C 24 58 FF 15
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 48 8B C4 48 81 EC ?? ?? ?? ?? 48 89 58 18 48 89 78 20 48 8D 48 88 FF 15
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 48 83 EC 28 E8 ?? ?? ?? ?? 48 83 C4 28 E9 48 89 5C 24
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 48 83 EC 28 E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 83 C4 28 C3
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 49 8B F8 8B DA 48 8B F1 83 FA 01 75 05 E8
ep_only = true
; format = pe

[DIE _Microsoft.6.sg [_Microsoft.6]]
; src=DIE _Microsoft.6 ()
signature = 4C 89 44 24 18 89 54 24 10 48 89 4C 24 08 48 83 EC 28 83 7C 24 38 01 75 05 E8
ep_only = true
; format = pe

[DIE __GenericHeuristicAnalysis_By_DosX.7.sg [__GenericHeuristicAnalysis_By_DosX.7]]
; src=DIE __GenericHeuristicAnalysis_By_DosX.7 ()
signature = 48 A1 ?? ?? ?? ?? ?? ?? ?? ?? FF E0
ep_only = true
; format = pe

[DIE bambam [protector_bambam.2]]
; src=DIE protector_bambam.2 (protector)
signature = 6A 14 E8 9A 05 00 00 ?? ?? 53 68 ?? ?? ?? ?? E8 6C FD FF FF
ep_only = true
; format = pe

[DIE bambam [protector_bambam.2]]
; src=DIE protector_bambam.2 (protector)
signature = 4D 5A 90 EB 52 E9 EB 64 A1 ?? ?? ?? ?? EB 8B 48 ?? ?? ?? EB 05 ?? ?? ?? ?? EB 66 81 38
ep_only = true
; format = pe

[DIE custom_sfx_installers.1.sg [custom_sfx_installers.1]]
; src=DIE custom_sfx_installers.1 ()
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 33 DB 53 FF 15 ?? ?? ?? ?? A3 ?? ?? ?? ?? 89 1D ?? ?? ?? ?? 89 1D ?? ?? ?? ?? E8 ?? ?? ?? ?? 39 1D
ep_only = true
; format = pe

[DIE custom_sfx_installers.1.sg [custom_sfx_installers.1]]
; src=DIE custom_sfx_installers.1 ()
signature = E8 8B 0D ?? ?? ?? ?? 56 57 BF ?? ?? ?? ?? BE ?? ?? ?? ?? 3B CF 74 ?? 85 CE 75 ?? E8 ?? ?? ?? ?? 8B C8
ep_only = true
; format = pe

[DIE custom_sfx_installers.1.sg [custom_sfx_installers.1]]
; src=DIE custom_sfx_installers.1 ()
signature = 64 A1 ?? ?? ?? ?? 55 8B EC 6A ?? 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? 50 A1 ?? ?? ?? ?? 64 89 25 ?? ?? ?? ?? 8B 0D
ep_only = true
; format = pe

[DIE dUP diablo2oo2's Universal Patcher [tool_dUP.6]]
; src=DIE tool_dUP.6 (tool)
signature = E8 55 8B EC 81 C4 ?? ?? ?? ?? 56 57 53 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? C7 45 ?? ?? ?? ?? ?? 6A ?? 68
ep_only = true
; format = pe

[DIE dePack [packer_dePACK.2]]
; src=DIE packer_dePACK.2 (packer)
signature = EB 60 68 ?? ?? ?? ?? 68 ?? ?? ?? ?? E8 55 8B EC 60 55 8B 75 ?? 8B 7D ?? E8 ?? ?? ?? ?? EB ?? 8B 1C 24 C3
ep_only = true
; format = pe

[DIE dePack [packer_dePACK.2]]
; src=DIE packer_dePACK.2 (packer)
signature = EB 60 90 EB 61 B8 ?? ?? ?? ?? FF E0
ep_only = true
; format = pe

[DIE distutils [installer_distutils.1]]
; src=DIE installer_distutils.1 (installer)
signature = E8 ?? ?? ?? ?? E9 6A 58 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 F6 89 75 ?? 8D 45 ?? 50 FF 15 ?? ?? ?? ?? 6A ?? 5F 89 7D ?? B8 ?? ?? ?? ?? 66 39 05 ?? ?? ?? ?? 75
ep_only = true
; format = pe

[DIE distutils [installer_distutils.1]]
; src=DIE installer_distutils.1 (installer)
signature = 6A ?? 68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 33 DB 89 5D ?? 53 8B 3D ?? ?? ?? ?? FF D7 66 ?? ?? ?? ?? 75 ?? 8B 48 ?? 03 C8 81 39 ?? ?? ?? ?? 75 ?? 0F B7
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = E9 15 13 00 00 E9 F0 12 00 00 E9 58 12 00 00 E9 AF 0C 00 00 E9 AE 02
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = 55 8B EC 81 EC ?? ?? 00 00 53 56 57 EB 0C 45 78 50 72 2D 76 2E 31 2E 32 2E
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = 55 8B EC 83 EC ?? 53 56 57 EB 0C 45 78 50 72 2D 76 2E 31 2E 33 2E
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = 55 8B EC 83 EC ?? 53 56 57 EB 0C 45 78 50 72 2D 76 2E 31 2E 34 2E
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = 8B EC 83 EC ?? 53 56 57 83 65 ?? ?? F3 EB 0C 65 58 50 72 2D 76 2E 31 2E 34 2E
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = 55 8B EC 83 EC ?? 53 56 57 83 65 ?? 00 F3 EB 0C 65 58 50 72 2D 76 2E 31 2E 34 2E 00
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 57 83 A5 ?? ?? ?? ?? ?? F3 EB 0C 65 58 50 72 2D 76 2E 31 2E 35 2E 00
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = 55 8B EC 81 EC ?? ?? ?? ?? 53 56 57 83 A5 ?? ?? ?? ?? ?? F3 EB 0C 65 58 50 72 2D 76 2E 31 2E 36 2E
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = ?? 68 ?? ?? ?? ?? E8 ?? ?? 81 EC ?? ?? ?? ?? 53 56 57 83 A5 ?? ?? ?? ?? ?? F3 EB 0C 65 58 50 72 2D 76 2E 31 2E 36 2E
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = 6A ?? 68 ?? ?? ?? ?? E8 ?? ?? 81 EC ?? ?? ?? ?? 53 56 57 83 A5 ?? ?? ?? ?? ?? F3 EB 0C 65 58 50 72 2D 76 2E 31 2E 36 2E
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = 6A ?? 6A ?? 6A ?? 6A ?? 68 ?? ?? ?? ?? E8 ?? ?? 81 EC ?? ?? ?? ?? 53 56 57 83 A5 ?? ?? ?? ?? ?? F3 EB 0C 65 58 50 72 2D 76 2E 31 2E 36 2E
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = EB 01 68 EB 01 ?? ?? ?? ?? 83 EC 0C 53 56 57 EB 01 ?? 83 3D ?? ?? ?? ?? 00 74 08 EB 01 E9 E9 56 01 00 00 EB 02
ep_only = true
; format = pe

[DIE eXPressor [protector_eXPressor.2]]
; src=DIE protector_eXPressor.2 (protector)
signature = 68 EB EB 55 8B EC 83 EC ?? 53 56 57 EB 83 3D ?? ?? ?? ?? ?? 74
ep_only = true
; format = pe

[DIE exepak [packer_exepak.1]]
; src=DIE packer_exepak.1 (packer)
signature = B9 ?? ?? ?? ?? 81 E9 ?? ?? ?? ?? 89 CB 83 E9 ?? BE ?? ?? ?? ?? 89 F7 03 3D ?? ?? ?? ?? F3 A4 8B 15 ?? ?? ?? ?? B8
ep_only = true
; format = elf

[DIE ezip [packer_ezip.2]]
; src=DIE packer_ezip.2 (packer)
signature = E9 19 32 00 00 E9 7C 2A 00 00 E9 19 24 00 00 E9 FF 23 00 00 E9 1E 2E 00 00 E9 88 2E 00 00 E9 2C 25 00 00 E9 AE 15 00 00 E9 77 2B 00 00 E9 87 02 00 00 E9 70 2E
ep_only = true
; format = pe

[DIE ezip [packer_ezip.2]]
; src=DIE packer_ezip.2 (packer)
signature = E9 ?? ?? ?? ?? E9 ?? ?? ?? ?? E9 ?? ?? ?? ?? E9 ?? ?? ?? ?? E9 ?? ?? ?? ?? E9 ?? ?? ?? ?? E9 ?? ?? ?? ?? E9 ?? ?? ?? ?? E9 ?? ?? ?? ?? E9 ?? ?? ?? ?? E9 ?? ?? ?? ?? CC
ep_only = true
; format = pe

[DIE hXOR [packer_hXOR.2]]
; src=DIE packer_hXOR.2 (packer)
signature = 55 89 E5 83 EC 18 C7 04 24 02 00 00 00 FF 15 38 42 41 00 E8 F8 FE FF FF 90 8D B4 26 00 00 00 00 55 89 E5 83 EC 18 C7 04 24 01 00 00 00 FF 15 38 42 41 00 E8 D8 FE FF FF 90 8D B4 26 00 00 00 00 55 89 E5 53 83 EC 14 8B 45 08 8B 00 8B 00 3D
ep_only = true
; format = pe

[DIE hmimys [packer_hmimys.2]]
; src=DIE packer_hmimys.2 (packer)
signature = E8 BA 00 00 00 ?? 00 00 00 00 ?? ?? 00 ?? ?? ?? ?? ?? ?? ?? 00 ?? ?? ?? 00 00 ?? ?? 00 ?? ?? ?? 00 ?? ?? ?? 00 ?? ?? ?? 00 ?? ?? ?? 00 ?? ?? ?? 00 ?? 00 00 00 00 00 00 00 ?? ?? ?? 00 00 00 00 00 00 00 00 00 ?? ?? ?? 00 ?? ?? ?? 00 00 00 00 00 00 00 00 00
ep_only = true
; format = pe

[DIE hmimys [packer_hmimys.2]]
; src=DIE packer_hmimys.2 (packer)
signature = BA ?? ?? ?? ?? FF E2 BA ?? ?? ?? ?? B8 ?? ?? ?? ?? 89 02 83 C2 ?? B8 ?? ?? ?? ?? 89 02 83 C2 ?? FF E2
ep_only = true
; format = pe

[DIE hmimys [packer_hmimys.2]]
; src=DIE packer_hmimys.2 (packer)
signature = E8 00 00 00 00 5D 83 ED 05 6A 00 FF 95 E1 0E 00 00 89 85 85 0E 00 00 8B 58 3C 03 D8 81 C3 F8 00 00 00
ep_only = true
; format = pe

[DIE hmimys [packer_hmimys.2]]
; src=DIE packer_hmimys.2 (packer)
signature = E8 5E AD 50 AD 50 97 AD 50 AD 50 AD 50 E8 C0 01 00 00 AD 50 AD 93 87 DE B9
ep_only = true
; format = pe

[DIE inPEct [joiner_inPEct.1]]
; src=DIE joiner_inPEct.1 (joiner)
signature = E8 00 00 00 00 5D 55 83 C5 20 8B F5 8B FE B9 ?? ?? ?? 00 BA ?? ?? ?? ?? AD 8B D8 33 C2 C1 C2 07 03 D3 AB E2 F3
ep_only = true
; format = pe

[DIE k.kryptor [protector_kkryptor.2]]
; src=DIE protector_kkryptor.2 (protector)
signature = EB 60 E8 ?? ?? ?? ?? 5E 8D ?? ?? B9 ?? ?? ?? ?? 49 33 C0 51 02 ?? ?? D3 C0 49 79 ?? 33 ?? ?? 59 00
ep_only = true
; format = pe

[DIE keygens.1.sg [keygens.1]]
; src=DIE keygens.1 ()
signature = 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? A1 ?? ?? ?? ?? A3 ?? ?? ?? ?? 6A ?? FF 35 ?? ?? ?? ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? A3 ?? ?? ?? ?? 68
ep_only = true
; format = pe

[DIE keygens.1.sg [keygens.1]]
; src=DIE keygens.1 ()
signature = 60 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 6A ?? 6A ?? 6A ?? E8 ?? ?? ?? ?? 50 6A ?? E8 ?? ?? ?? ?? 50 E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 8B F8 83 C7 ?? F6 47
ep_only = true
; format = pe

[DIE keygens.1.sg [keygens.1]]
; src=DIE keygens.1 ()
signature = 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 68 ?? ?? ?? ?? 6A ?? 6A ?? 6A ?? 6A ?? 68 ?? ?? ?? ?? 6A ?? 6A ?? 6A ?? 68 ?? ?? ?? ?? 6A ?? 6A ?? 6A ?? 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 6A
ep_only = true
; format = pe

[DIE keygens.1.sg [keygens.1]]
; src=DIE keygens.1 ()
signature = 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 6A ?? 68 ?? ?? ?? ?? 6A ?? 6A ?? 50 E8 ?? ?? ?? ?? 50 E8 ?? ?? ?? ?? C3
ep_only = true
; format = pe

[DIE keygens.1.sg [keygens.1]]
; src=DIE keygens.1 ()
signature = 6A ?? E8 ?? ?? ?? ?? A3 ?? ?? ?? ?? 33 C0 66 B8 ?? ?? 6A ?? 68 ?? ?? ?? ?? 6A ?? 50 FF 35 ?? ?? ?? ?? E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? C8 ?? ?? ?? 53 57 56 33 C0 66 8B 45 ?? 66 3D ?? ?? 75 ?? EB
ep_only = true
; format = pe

[DIE kkrunchy [packer_kkrunchy.2]]
; src=DIE packer_kkrunchy.2 (packer)
signature = BD ?? ?? ?? ?? C7 45 ?? ?? ?? ?? ?? B8 ?? ?? ?? ?? 89 45 04 89 45 54 50 C7 45 10
ep_only = true
; format = pe

[DIE kkrunchy [packer_kkrunchy.2]]
; src=DIE packer_kkrunchy.2 (packer)
signature = BD ?? ?? ?? ?? C7 45 ?? ?? ?? ?? ?? FF 4D 08 C6 45 0C 05 8D 7D 14 31 C0 B4 04 89 C1 F3 AB BF
ep_only = true
; format = pe

[DIE kkrunchy [packer_kkrunchy.2]]
; src=DIE packer_kkrunchy.2 (packer)
signature = BD ?? ?? ?? ?? C7 ?? ?? ?? ?? ?? ?? FC FF 4D 08 31 D2 8D 7D 30 BE
ep_only = true
; format = pe

[DIE kkrunchy [packer_kkrunchy.2]]
; src=DIE packer_kkrunchy.2 (packer)
signature = BD ?? ?? ?? ?? C7 45 00 ?? ?? ?? ?? FF 4D 08 C6 45 0C 05
ep_only = true
; format = pe

[DIE kkrunchy [packer_kkrunchy.2]]
; src=DIE packer_kkrunchy.2 (packer)
signature = BD ?? ?? ?? ?? C7 45 00 ?? ?? ?? ?? B8 ?? ?? ?? ?? 89 45 04 89 45 54 50 C7 45 10
ep_only = true
; format = pe

[DIE kkrunchy [packer_kkrunchy.2]]
; src=DIE packer_kkrunchy.2 (packer)
signature = BD ?? ?? ?? ?? C7 45 00 ?? ?? ?? ?? B8 ?? ?? ?? ?? 89 45 04 89 45 58 50 C7 45 10
ep_only = true
; format = pe

[DIE longwasu [packer_longwasu.2]]
; src=DIE packer_longwasu.2 (packer)
signature = E8 C5 03 00 00 E9 74 FE FF FF 55 8B EC 6A 00 FF 15 10 20 40 00 FF 75 08 FF 15 3C 20 40 00
ep_only = true
; format = pe

[DIE mPack [packer_mPack.2]]
; src=DIE packer_mPack.2 (packer)
signature = E9 00 00 00 00 60 E8 14 00 00 00 5D 81 ED 00 00 00 00 6A 45 E8 A3 00 00 00 68 00 00 00 00 E8 58 61 E8 AA 00 00 00 4E
ep_only = true
; format = pe

[DIE mPack [packer_mPack.2]]
; src=DIE packer_mPack.2 (packer)
signature = 55 8B EC 83 ?? ?? 33 C0 89 45 F0 B8 ?? ?? ?? ?? E8 67 C4 FF FF 33 C0 55 68 ?? ?? ?? ?? 64 FF 30 64 89 20 8D 55 F0 33 C0 E8 93 C8 FF FF
ep_only = true
; format = pe

[DIE mkfPack [packer_mkfPack.2]]
; src=DIE packer_mkfPack.2 (packer)
signature = E8 5B 81 EB ?? ?? ?? ?? 8B 93 ?? ?? ?? ?? 53 6A ?? 68 ?? ?? ?? ?? 52 6A ?? FF 93 ?? ?? ?? ?? 5B 8B F0 8B BB ?? ?? ?? ?? 03 FB 56 57 E8 ?? ?? ?? ?? 83 C4 ?? 8D 93 ?? ?? ?? ?? 52 53 FF E6
ep_only = true
; format = pe

[DIE movfuscator [compiler_movfuscator.4]]
; src=DIE compiler_movfuscator.4 (compiler)
signature = A1 ?? ?? ?? ?? 8B 98 ?? ?? ?? ?? 8B 03 BA ?? ?? ?? ?? 66 8B 94 00 ?? ?? ?? ?? 89 13 A1 ?? ?? ?? ?? 8B 98
ep_only = true
; format = elf

[DIE movfuscator [compiler_movfuscator.4]]
; src=DIE compiler_movfuscator.4 (compiler)
signature = 89 25 ?? ?? ?? ?? 8B 25 ?? ?? ?? ?? 8B A4 24 ?? ?? ?? ?? 8B A4 24 ?? ?? ?? ?? 8B A4 24 ?? ?? ?? ?? 8B A4 24
ep_only = true
; format = elf

[DIE mucki's protector [protector_muckis_protector.2]]
; src=DIE protector_muckis_protector.2 (protector)
signature = E8 24 00 00 00 8B 4C 24 0C C7 01 17 00 01 00 C7 81 B8 00 00 00 00 00 00 00 31 C0 89 41 14 89 41 18 80 6A 00
ep_only = true
; format = pe

[DIE nPack [packer_nPack.2]]
; src=DIE packer_nPack.2 (packer)
signature = 83 3D ?? ?? ?? ?? ?? 75 05 E9 01 00 00 00 C3 E8 41 00 00 00 B8 ?? ?? ?? ?? 2B 05 ?? ?? ?? ?? A3 ?? ?? ?? ?? E8 5E 00 00 00 E8
ep_only = true
; format = pe

[DIE nPack [packer_nPack.2]]
; src=DIE packer_nPack.2 (packer)
signature = 83 3D ?? ?? ?? ?? ?? 75 05 E9 01 00 00 00 C3 E8 46 00 00 00 E8 73 00 00 00 B8 ?? ?? ?? ?? 2B 05 ?? ?? ?? ?? A3 ?? ?? ?? ?? E8 9C 00 00 00 E8
ep_only = true
; format = pe

[DIE nPack [packer_nPack.2]]
; src=DIE packer_nPack.2 (packer)
signature = 83 3C 24 ?? 0F 84 ?? ?? ?? ?? 8D 64 24
ep_only = true
; format = pe

[DIE packerPE32 [packer_packerPE32.2]]
; src=DIE packer_packerPE32.2 (packer)
signature = E8 1B 03 00 00 E9 06 FE FF FF CC CC CC CC CC CC
ep_only = true
; format = pe

[DIE pe_infector [cryptor_pe_infector.2]]
; src=DIE cryptor_pe_infector.2 (cryptor)
signature = 60 55 8B EC 81 EC 00 02 00 00 E8 3B 00 00 00 8B D8 6A 00 53
ep_only = true
; format = pe

[DIE permafrost [cryptor_permafrost.2]]
; src=DIE cryptor_permafrost.2 (cryptor)
signature = E8 00 00 00 00 5D 48 8D 9D ?? ?? ?? ?? 48 BE ?? ?? ?? ?? ?? ?? ?? ?? 49 BA 25 23 22 84 E4 9C F2 CB 49 BB B3 01 00 00 00 01 00 00 48 8D BD FB FF FF FF B9 0F 00 00 00
ep_only = true
; format = pe

[DIE pkr_ce1a [packer_pkr_ce1a.2]]
; src=DIE packer_pkr_ce1a.2 (packer)
signature = E8 ?? ?? ?? ?? E9 6A ?? 68 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE player_players.1.sg [player_players.1]]
; src=DIE player_players.1 ()
signature = EB A1 ?? ?? ?? ?? C1 E0 ?? A3 ?? ?? ?? ?? 52 6A ?? E8 ?? ?? ?? ?? 8B D0 E8 ?? ?? ?? ?? 5A E8 ?? ?? ?? ?? E8
ep_only = true
; format = pe

[DIE simple patch [tool_simple_patch.6]]
; src=DIE tool_simple_patch.6 (tool)
signature = B8 01 00 00 00 C2
ep_only = true
; format = pe

[DIE tElock [protector_tElock.2]]
; src=DIE protector_tElock.2 (protector)
signature = 66 8B C0 8D 24 24 EB 01 EB 60 EB 01 EB 9C E8 00 00 00 00 5E 83 C6 50 8B FE 68
ep_only = true
; format = pe

[DIE tElock [protector_tElock.2]]
; src=DIE protector_tElock.2 (protector)
signature = C1 EE 00 66 8B C9 EB 01 EB 60 EB 01 EB 9C E8 00 00 00 00 5E 83 C6
ep_only = true
; format = pe

[DIE tElock [protector_tElock.2]]
; src=DIE protector_tElock.2 (protector)
signature = 66 8B C0 8D 24 24 60 9C E8 00 00 00 00 5D D1 4D
ep_only = true
; format = pe

[DIE unknwown cryptor [cryptors_2.2]]
; src=DIE cryptors_2.2 (cryptor)
signature = 90 90 90 90 90 90 60 9C E8 00 00 00 00 5D D1 4D ?? 81 6D ?? ?? ?? ?? ?? D7 09 D8 AB
ep_only = true
; format = pe

[DIE woody_woodpacker [packer_woody_woodpacker.2]]
; src=DIE packer_woody_woodpacker.2 (packer)
signature = 0A C1 AE 6A AA ?? ?? 42 42 0A C1 86 6A AB ?? BC BD BD 8E 8E
ep_only = true
; format = pe

[DIE wrappe [sfx_wrappe.1]]
; src=DIE sfx_wrappe.1 (sfx)
signature = 55 48 89 E5 48 83 EC 20 48 8B 05 51 E9 07 00 C7 00 00 00 00 00 E8 66 FD FF FF 90 90
ep_only = true
; format = pe

[DIE yzPack [packer_yzPack.2]]
; src=DIE packer_yzPack.2 (packer)
signature = 5A 52 45 60 83 EC 18 8B EC 8B FC 33 C0 64 8B 40 30 78 0C 8B 40 0C 8B 70 1C AD 8B 40 08 EB 09 8B 40 34 83 C0 7C 8B 40 3C AB E9
ep_only = true
; format = pe

[DIE yzPack [packer_yzPack.2]]
; src=DIE packer_yzPack.2 (packer)
signature = 25 ?? ?? ?? ?? 61 87 CC 55 45 45 55 81 ED CA 00 00 00 55 A4 B3 02 FF 14 24 73 F8 33 C9 FF 14 24 73 18 33 C0 FF 14 24 73 1F B3
ep_only = true
; format = pe

[DIE zstd-pe-packer [packer_zstd_pe_packer.2]]
; src=DIE packer_zstd_pe_packer.2 (packer)
signature = 48 89 5C 24 08 57 48 83 EC 20 33 C9 FF 15 5E EB 00 00 4C 8B C0 B8 4D 5A 00 00 66 41 39 00
ep_only = true
; format = pe

[DIE zstd-pe-packer [packer_zstd_pe_packer.2]]
; src=DIE packer_zstd_pe_packer.2 (packer)
signature = 48 89 5C 24 08 57 48 83 EC 20 33 C9 FF 15 2A AE 00 00 4C 8B C0 B8 4D 5A 00 00 66 41 39 00
ep_only = true
; format = pe

