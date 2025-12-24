import mido

class Qu16MIDIController:
    def __init__(self):
        self.port_name = self._find_qu16_port()
        if not self.port_name:
            raise RuntimeError("Qu-16 MIDI port not found.")

        self.outport = mido.open_output(self.port_name)
        print(f"Connect: {self.port_name}")

    def _find_qu16_port(self):
        for name in mido.get_output_names():
            if "QU" in name.upper():
                return name
        return None

    def _send_nrpn(self, channel, ch_num, param_id, value, vx=0x07):
        """
        Send NRPN message as:
        Bn 63 ch_num
        Bn 62 param_id
        Bn 06 value
        Bn 26 vx
        """
        status = 0xB0 | ((channel - 1) & 0x0F)

        messages = [
            mido.Message('control_change', channel=channel-1, control=0x63, value=ch_num),
            mido.Message('control_change', channel=channel-1, control=0x62, value=param_id),
            mido.Message('control_change', channel=channel-1, control=0x06, value=value),
            mido.Message('control_change', channel=channel-1, control=0x26, value=vx)
        ]

        for msg in messages:
            self.outport.send(msg)

    def apply_eq_cut(self, band_num, gain=0x00):
        """
        Apply EQ cut on HF Gain using NRPN:
        - CH (channel number): 0x20 + ch_num
        - ID: 0x09 (HF Gain)
        - VA: gain (0x00–0x7F)
        - VX: 0x07 (default)
        """
        if not self.outport:
            print("MIDI not initialized.")
            return


        CH = 0x67        # Main LR GEQ
        EQ_ID = 0x70     # GEQ Gain control
        CONTEXT = band_num  # VX = band number (0–27)

        self._send_nrpn(channel=1, ch_num=CH, param_id=EQ_ID, value=gain, vx=CONTEXT)
        print(f"GEQ Cut — Band:{band_num}, Gain:{hex(gain)}")

    def close(self):
        if self.outport:
            self.outport.close()
            print("MIDI port closed.")
