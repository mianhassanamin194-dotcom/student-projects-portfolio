import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from sklearn.linear_model import LinearRegression
import os

# ==========================
# 1. LOAD CLEANED MERGED DATA
# ==========================
df = pd.read_excel("BTC_MERGED_DATA.xlsx")
df = df[['Date', 'Close_binance']]
df = df.dropna()
df['Date'] = pd.to_datetime(df['Date'])
df['Date_num'] = df['Date'].map(pd.Timestamp.toordinal)

# ==========================
# 2. TRAIN LINEAR REGRESSION
# ==========================
X = df[['Date_num']]
y = df['Close_binance']
model = LinearRegression()
model.fit(X, y)

# ==========================
# 3. LOOP FOR MULTIPLE PREDICTIONS
# ==========================
predictions = []  # store predicted dates and prices

print("\nBitcoin Price Prediction Model")
print("Enter 'exit' anytime to finish and plot results.\n")

last_date = df['Date'].max()

while True:
    user_input = input("Enter number of days into the future to predict (or 'exit'): ")
    if user_input.lower() == 'exit':
        break
    if not user_input.isdigit():
        print("Please enter a valid number or 'exit'.")
        continue

    days = int(user_input)
    future_date = last_date + pd.Timedelta(days=days)
    future_num = pd.DataFrame([[future_date.toordinal()]], columns=['Date_num'])
    predicted_price = model.predict(future_num)[0]

    predictions.append((future_date, predicted_price))

    print(f"Predicted BTC Price on {future_date.date()}: ${round(predicted_price, 2)}\n")

# ==========================
# 4. PLOT HISTORICAL + PREDICTIONS
# ==========================
plt.figure(figsize=(12,6))
plt.plot(df['Date'], df['Close_binance'], label="Historical Price")
if predictions:
    pred_dates, pred_prices = zip(*predictions)
    plt.scatter(pred_dates, pred_prices, color='red', label="Predicted Prices")
plt.xlabel("Date")
plt.ylabel("BTC Price (USD)")
plt.title("Bitcoin Price Trend + Predictions")
plt.grid(True)
plt.legend()
plt.show()

# ==========================
# 5. SAVE PROCESSED DATA + PREDICTIONS TO ONEDRIVE
# ==========================
# Automatically detect OneDrive path for student/work account

# ==========================
# 5. SAVE PROCESSED DATA + PREDICTIONS TO ONEDRIVE
# ==========================
onedrive_path = os.environ.get('OneDriveCommercial') or os.environ.get('OneDrive')
if not onedrive_path:
    raise Exception("Could not find OneDrive folder. Make sure OneDrive is running and logged in.")

output_folder = os.path.join(onedrive_path, "Documents", "BTC_Project")
os.makedirs(output_folder, exist_ok=True)
output_path = os.path.join(output_folder, "BTC_Yahoo_Processed_with_Predictions.xlsx")

# Load existing file or use historical data
existing_df = pd.read_excel(output_path) if os.path.exists(output_path) else df.copy()
existing_df['Date'] = pd.to_datetime(existing_df['Date'])

# Add new predictions and save
if predictions:
    pred_df = pd.DataFrame(predictions, columns=['Date', 'Predicted_Close'])
    full_df = pd.merge(existing_df, pred_df, on='Date', how='outer')
else:
    full_df = existing_df

full_df.sort_values('Date').reset_index(drop=True).to_excel(output_path, index=False)
print(f"\nProcessed BTC data with predictions saved to OneDrive at: {output_path}")



# Combine historical data with predictions
pred_df = pd.DataFrame(predictions, columns=['Date', 'Predicted_Close'])
full_df = pd.merge(df, pred_df, on='Date', how='outer')
full_df = full_df.sort_values('Date').reset_index(drop=True)

output_path = os.path.join(output_folder, "BTC_Yahoo_Processed_with_Predictions.xlsx")
full_df.to_excel(output_path, index=False)

print(f"\nProcessed BTC data with predictions saved to OneDrive at: {output_path}")