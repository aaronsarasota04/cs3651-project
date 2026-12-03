import os
import pandas as pd

os.chdir(r"C:\Users\rahim\OneDrive\Documents\Webserver")

print(os.getcwd())
print(os.listdir())

from sklearn.model_selection import train_test_split
from sklearn.preprocessing import StandardScaler
from sklearn.neural_network import MLPRegressor
from sklearn.metrics import mean_absolute_error, mean_squared_error, r2_score
import pandas as pd
import numpy as np

temp = pd.read_csv("temp.txt")
pressure = pd.read_csv("pressure.txt")

pressure[['pres1', 'pres2', 'pres3']] = pressure[
    ['pres1', 'pres2', 'pres3']
].apply(pd.to_numeric, errors='coerce')

pressure['presavg'] = pressure[['pres1', 'pres2', 'pres3']].mean(axis=1)

data = pd.merge(
    temp,
    pressure,
    on=['station', 'station_name', 'valid(UTC)'],
    how='inner'
)

def calculate_humidity(temp_f, dewpoint_f):
    # Convert Fahrenheit to Celsius
    T = (temp_f - 32) * 5/9
    Td = (dewpoint_f - 32) * 5/9

    # Magnus formula
    humidity = 100 * (
        np.exp((17.625 * Td) / (243.04 + Td)) /
        np.exp((17.625 * T) / (243.04 + T))
    )

    return np.clip(humidity, 0, 100)

# Create RH column
data["RH"] = calculate_humidity(
    data["tmpf"].apply(pd.to_numeric, errors='coerce'),
    data["dwpf"].apply(pd.to_numeric, errors='coerce')
)

# Temperature history
data["temp_10min"] = data["tmpf"].shift(1)
data["temp_20min"] = data["tmpf"].shift(2)
data["temp_30min"] = data["tmpf"].shift(3)

# Pressure history
data["pressure_10min"] = data["presavg"].shift(1)
data["pressure_20min"] = data["presavg"].shift(2)
data["pressure_30min"] = data["presavg"].shift(3)

# Humidity history
data["RH_10min"] = data["RH"].shift(1)
data["RH_20min"] = data["RH"].shift(2)
data["RH_30min"] = data["RH"].shift(3)

# Target: temperature 10 minutes into the future
data["target"] = data["tmpf"].shift(-1)

features= ['tmpf', 'presavg', 'RH', 'temp_10min', 'temp_20min', 'temp_30min', 'pressure_10min', 'pressure_20min', 'pressure_30min', 'RH_10min', 'RH_20min', 'RH_30min']

data["target"] = pd.to_numeric(data["target"], errors="coerce")
data = data.dropna(subset=features + ["target"])

# Prepare X and y
X = data[features].to_numpy(dtype=float)
y = data["target"].to_numpy(dtype=float)

X_train, X_test, y_train, y_test = train_test_split(
    X,
    y,
    test_size=0.2,
    shuffle=False
)

# Normalize inputs
scaler = StandardScaler()

X_train = scaler.fit_transform(X_train)
X_test = scaler.transform(X_test)

model = MLPRegressor(
    hidden_layer_sizes=(16, 8),
    activation="relu",
    solver="adam",
    learning_rate_init=0.001,
    max_iter=2000,
    early_stopping=False,
    random_state=42
)

# Train
model.fit(X_train, y_train)

# Predictions
predictions = model.predict(X_test)

# Evaluate
print("\nMODEL PERFORMANCE")
print("-------------------------")
print("MAE:", mean_absolute_error(y_test, predictions))
print("RMSE:", np.sqrt(mean_squared_error(y_test, predictions)))
print("R2:", r2_score(y_test, predictions))

# Baseline: predict current temperature
baseline = X_test[:, 0] * scaler.scale_[0] + scaler.mean_[0]

print("\nBASELINE MAE:",
      mean_absolute_error(y_test, baseline))


# ==========================================
# EXPORT TRAINED MODEL TO ESP32 C++ HEADER
# ==========================================

def format_array(name, array):
    array = np.asarray(array, dtype=np.float32)

    if array.ndim == 1:
        values = ", ".join(f"{v:.9g}f" for v in array)
        return f"const float {name}[{len(array)}] = {{{values}}};"

    rows = []
    for row in array:
        values = ", ".join(f"{v:.9g}f" for v in row)
        rows.append("    {" + values + "}")

    return (
        f"const float {name}[{array.shape[0]}]"
        f"[{array.shape[1]}] = {{\n"
        + ",\n".join(rows)
        + "\n};"
    )


header = """#pragma once

#include <Arduino.h>
#include <math.h>

// Neural Network: 12 -> 16 -> 8 -> 1

"""

# Export normalization parameters
header += format_array("scaler_mean", scaler.mean_) + "\n"
header += format_array("scaler_scale", scaler.scale_) + "\n\n"

# Export neural network weights
header += format_array("W1", model.coefs_[0].T) + "\n"
header += format_array("b1", model.intercepts_[0]) + "\n\n"

header += format_array("W2", model.coefs_[1].T) + "\n"
header += format_array("b2", model.intercepts_[1]) + "\n\n"

header += format_array("W3", model.coefs_[2].T) + "\n"
header += format_array("b3", model.intercepts_[2]) + "\n\n"

# Prediction function
header += """
inline float predictTemperature(const float input[12]) {

    float normalized[12];

    // StandardScaler normalization
    for (int i = 0; i < 12; i++) {
        normalized[i] =
            (input[i] - scaler_mean[i]) / scaler_scale[i];
    }

    // Hidden layer 1: 12 -> 16
    float layer1[16];

    for (int j = 0; j < 16; j++) {
        float sum = b1[j];

        for (int i = 0; i < 12; i++) {
            sum += normalized[i] * W1[j][i];
        }

        // ReLU activation
        layer1[j] = fmaxf(0.0f, sum);
    }

    // Hidden layer 2: 16 -> 8
    float layer2[8];

    for (int j = 0; j < 8; j++) {
        float sum = b2[j];

        for (int i = 0; i < 16; i++) {
            sum += layer1[i] * W2[j][i];
        }

        layer2[j] = fmaxf(0.0f, sum);
    }

    // Output layer: 8 -> 1
    float output = b3[0];

    for (int i = 0; i < 8; i++) {
        output += layer2[i] * W3[0][i];
    }

    return output;
}
"""

with open("weather_model.h", "w") as f:
    f.write(header)

print("Successfully exported weather_model.h")
