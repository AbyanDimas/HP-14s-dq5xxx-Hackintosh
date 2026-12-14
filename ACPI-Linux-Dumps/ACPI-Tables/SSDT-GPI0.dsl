/*
 * Intel ACPI Component Architecture
 * AML/ASL+ Disassembler version 20200925 (64-bit version)
 * Copyright (c) 2000 - 2020 Intel Corporation
 * 
 * Disassembling to symbolic ASL+ operators
 *
 * Disassembly of /Users/abyan/HP-14s-dq5xxx-Hackintosh/ACPI-Linux-Dumps/ACPI-Tables/SSDT-GPI0.aml, Mon Dec 14 20:46:50 2026
 *
 * Original Table Header:
 *     Signature        "SSDT"
 *     Length           0x00000054 (84)
 *     Revision         0x02
 *     Checksum         0x98
 *     OEM ID           "HACK"
 *     OEM Table ID     "GPI0"
 *     OEM Revision     0x00000000 (0)
 *     Compiler ID      "INTL"
 *     Compiler Version 0x20240927 (539232551)
 */
DefinitionBlock ("", "SSDT", 2, "HACK", "GPI0", 0x00000000)
{
    External (_SB_.GPI0, DeviceObj)
    External (GPHD, FieldUnitObj)

    Scope (_SB.GPI0)
    {
        Method (_INI, 0, NotSerialized)  // _INI: Initialize
        {
            GPHD = Zero
        }
    }
}

