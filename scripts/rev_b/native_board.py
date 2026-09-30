"""Select the moisture board explicitly; never act on a different open PCB."""
from pathlib import Path
from kipy import KiCad
from kipy.errors import ConnectionError, ApiError

def board():
 for p in Path('/tmp/kicad').glob('*.sock'):
  try:
   b=KiCad(socket_path='ipc://'+str(p),timeout_ms=30000).get_board()
   if b.name=='nrf-moisture-sensor.kicad_pcb':return b
  except (ConnectionError,TimeoutError,ApiError):continue
 raise RuntimeError('Canonical moisture board is not available through KiCad IPC')
