from generic_scpi_driver import GenericDriver
from generic_scpi_driver.session import Session
from generic_scpi_driver.visa_session import get_com_port_by_hwid
from serial import Serial


class _RelockerSerialInstance(Session):
    def __init__(self, id, **kwargs):
        print("serial instance started")
        if id == "test":
            id = "USB VID:PID=0403:6001 SER=AQ01QRN0"
        id_resolved = get_com_port_by_hwid(id)
        self.ser = Serial(id_resolved, 57600, timeout=1)

    def close(self):
        self.ser.close()
        self.ser = None

    def flush(self, *args, **kwargs):
        pass

    def write(self, msg):
        """Send a message without waiting for a reply"""
        if self.ser is None:
            raise RuntimeError("This controller has been closed")

        self.ser.write(b"%s\r\n" % msg.encode())

    def query(self, msg):
        """Send a message and return the reply"""
        self.write(msg)

        # This device repeats the command before it replies for some reason,
        # so ignore the first line
        _ = self.ser.readline()
        line = self.ser.readline()

        return line.decode()[:-2]

    def query_multiline(self, msg, lines=-1):
        """Send a message and return a multiline reply
        returns 'lines' lines"""
        self.write(msg)
        lines = self.ser.readlines(lines)
        lines_decoded = [line.decode()[:-2] for line in lines]
        return lines_decoded


class RelockerDriver(GenericDriver):
    """Driver for Imperial AION relocker board"""

    session_factory = _RelockerSerialInstance

    def __init__(self, n_relockers, **kwargs):
        super().__init__(**kwargs)
        self.relockers = []
        for i in range(n_relockers):
            self.relockers.append(RelockerChannel(i, self.instr))

    def ping(self):
        return True

    def identify(self):
        return self.instr.query_multiline("*IDN?")

    def _register_channel_query(
        self, channel: int, method_name: str, device_command: str, **kwargs
    ):
        self._register_query(
            method_name, " ".join([device_command, str(channel)]), **kwargs
        )


class RelockerChannel:
    def __init__(self, channel: int, session: _RelockerSerialInstance):
        self.channel = channel
        self.session = session

    def get_read_voltages(self):
        voltages = self.session.query_multiline(f"RSLT?:VOLT {self.channel}")
        voltages = voltages[:-2]  # remove error code

    def get_result(self):
        return self.session.query_multiline(f"RSLT? {self.channel}")


# RelockerDriver._register_query("identify", "*IDN?")

RelockerDriver._register_query(
    "set_dac_ch",
    "VOLT",
    args=[
        GenericDriver.Arg(name="channel", validator=str),
        GenericDriver.Arg(name="voltage", validator=str),
    ],
)

RelockerDriver._register_query(
    "read_adc_ch",
    "VOLT?",
    args=[
        GenericDriver.Arg(name="channel", validator=str),
    ],
)

RelockerDriver._register_query(
    "set_auto",
    "AUTO",
    args=[
        GenericDriver.Arg(name="channel", validator=str),
        GenericDriver.Arg(name="bool", validator=str),
    ],
)

RelockerDriver._register_query(
    "relock",
    "RLCK",
    args=[
        GenericDriver.Arg(name="channel", validator=str),
    ],
)

RelockerDriver._register_query(
    "set_scan_settings",
    "SETT:SCAN",
    args=[
        GenericDriver.Arg(name="channel", validator=str),
        GenericDriver.Arg(name="v_min", validator=str),
        GenericDriver.Arg(name="v_max", validator=str),
        GenericDriver.Arg(name="n_steps", validator=str),
    ],
)

RelockerDriver._register_query(
    "set_lock_settings",
    "SETT:LOCK",
    args=[
        GenericDriver.Arg(name="channel", validator=str),
        GenericDriver.Arg(name="window_frac", validator=str),
        GenericDriver.Arg(name="min_diff", validator=str),
        GenericDriver.Arg(name="v_lock_threshold", validator=str),
        GenericDriver.Arg(name="v_rise_threshold", validator=str),
        GenericDriver.Arg(name="wait_time", validator=str),
        GenericDriver.Arg(name="auto_relock", validator=str),
    ],
)

RelockerDriver._register_query(
    "scan",
    "SCAN",
    args=[
        GenericDriver.Arg(name="channel", validator=str),
        GenericDriver.Arg(name="v_min", validator=str),
        GenericDriver.Arg(name="v_max", validator=str),
        GenericDriver.Arg(name="v_step", validator=str),
        GenericDriver.Arg(name="freq", validator=str),
    ],
)

RelockerDriver._register_query(
    "reset_board",
    "*RST",
)

RelockerDriver._register_query(
    "reset_outputs",
    "*RST:VOLT",
)

RelockerDriver._register_query(
    "set_global_settings",
    "SETT:GLOB",
    args=[
        GenericDriver.Arg(name="relocker_0", validator=str),
        GenericDriver.Arg(name="relocker_1", validator=str),
        GenericDriver.Arg(name="relocker_2", validator=str),
        GenericDriver.Arg(name="relocker_4", validator=str),
        GenericDriver.Arg(name="watcher_ch", validator=str),
    ],
)
