from generic_scpi_driver import get_controller_func

from driver import RelockerDriver

main = get_controller_func("RelockerDriver", 8888, RelockerDriver)


if __name__ == "__main__":
    main()
