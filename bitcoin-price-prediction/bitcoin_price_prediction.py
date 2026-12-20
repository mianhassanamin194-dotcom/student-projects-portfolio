import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from pathlib import Path
from sklearn.linear_model import LinearRegression
from sklearn.metrics import mean_absolute_error, mean_squared_error, r2_score

project_dir = Path(__file__).resolve().parent
data_path = project_dir / "data" / "BTC_MERGED_DATA.xlsx"
df = pd.read_excel(data_path)
df = df[["Date", "Close_binance"]].dropna()
df["Date"] = pd.to_datetime(df["Date"])
df = df.sort_values("Date").reset_index(drop=True)
df["Date_num"] = df["Date"].map(pd.Timestamp.toordinal)

if len(df) < 5:
    raise ValueError("At least five valid dated price rows are required.")

X = df[["Date_num"]]
y = df["Close_binance"]
split_index = max(1, int(len(df) * 0.8))
split_index = min(split_index, len(df) - 1)

evaluation_model = LinearRegression()
evaluation_model.fit(X.iloc[:split_index], y.iloc[:split_index])
holdout_predictions = evaluation_model.predict(X.iloc[split_index:])
holdout_actual = y.iloc[split_index:]

print("\nChronological hold-out evaluation (final 20% of observations)")
print(f"R-squared: {r2_score(holdout_actual, holdout_predictions):.4f}")
print(f"Mean absolute error: ${mean_absolute_error(holdout_actual, holdout_predictions):,.2f}")
rmse = np.sqrt(mean_squared_error(holdout_actual, holdout_predictions))
print(f"Root mean squared error: ${rmse:,.2f}")

model = LinearRegression()
model.fit(X, y)
predictions = []
last_date = df["Date"].max()

print("\nBitcoin Price Prediction Model")
print("Enter 'exit' anytime to finish and plot results.\n")

while True:
    user_input = input("Enter number of days into the future to predict (or 'exit'): ")
    if user_input.lower() == 'exit':
        break
    if not user_input.isdigit() or int(user_input) < 1:
        print("Please enter a positive whole number or 'exit'.")
        continue

    days = int(user_input)
    future_date = last_date + pd.Timedelta(days=days)
    future_num = pd.DataFrame([[future_date.toordinal()]], columns=["Date_num"])
    predicted_price = model.predict(future_num)[0]

    predictions.append((future_date, predicted_price))

    print(f"Predicted BTC Price on {future_date.date()}: ${round(predicted_price, 2)}\n")

plt.figure(figsize=(12, 6))
plt.plot(df["Date"], df["Close_binance"], label="Historical Price")
if predictions:
    pred_dates, pred_prices = zip(*predictions)
    plt.scatter(pred_dates, pred_prices, color="red", label="Predicted Prices")
plt.xlabel("Date")
plt.ylabel("BTC Price (USD)")
plt.title("Bitcoin Price Trend + Predictions")
plt.grid(True)
plt.legend()

output_dir = project_dir / "outputs"
output_dir.mkdir(exist_ok=True)
output_path = output_dir / "BTC_Price_Predictions.xlsx"
historical_data = df[["Date", "Close_binance"]]
predicted_data = pd.DataFrame(predictions, columns=["Date", "Predicted_Close"])
output_data = pd.merge(historical_data, predicted_data, on="Date", how="outer")
output_data.sort_values("Date").reset_index(drop=True).to_excel(output_path, index=False)
print(f"\nProcessed Bitcoin data and predictions saved to: {output_path}")

plt.show()