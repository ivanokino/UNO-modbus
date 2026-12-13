all:
		arduino-cli compile -b arduino:avr:uno -e .

clean:
		rm -fr build
