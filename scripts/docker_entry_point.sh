#!/bin/bash

cd ./bin

./UniversalDeviceService &

./UniversalDeviceFrontendService &

if [ "$1" = "test" ]; then
    # Simulators read settings and authentication.json next to the binary.
    # In Docker those files live in the mounted /opt/UniversalDevice.
    files="authentication.json ThermometerSimulator.json RelaySimulator.json UniversalDeviceSimulator.json"
    for file in $files; do
        if [ ! -f "/opt/UniversalDevice/$file" ]; then
            echo "Missing /opt/UniversalDevice/$file" >&2
            exit 1
        fi
        cp "/opt/UniversalDevice/$file" "./$file"
    done

    ./ThermometerSimulator &
    ./RelaySimulator &
    ./UniversalDeviceSimulator &
fi

# wait for any process to be finished
wait -n

# return fail code
exit $?
