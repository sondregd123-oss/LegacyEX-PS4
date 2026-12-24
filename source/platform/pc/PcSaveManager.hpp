#ifndef PLATFORM_PC_PCSAVEMANAGER_HPP
#define PLATFORM_PC_PCSAVEMANAGER_HPP

bool PcSaveManagerFound();
void PcSaveManagerOpen(int pad);
bool PcSaveManagerIsOpen();
bool PcSaveManagerClosed(int pad);

#endif
