
from flask import Flask, request, jsonify
app = Flask(__name__)

@app.route("/bme280ltr390/data", methods=["POST"])
def receive_sensor():

    data = request.get_json(silent=True)

    if data is None:
        return jsonify({
            "status": "error",
            "message": "Invalid JSON"
        }), 400

    print("Received sensor data:", data)

    return jsonify({
        "status": "success",
        "message": "Sensor data received!"
    }), 200


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)
