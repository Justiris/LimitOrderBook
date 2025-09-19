import pandas as pd

message = pd.read_csv("data/messages/12302019.NASDAQ_ITCH50_AAPL_message.csv")

with open("data/input.txt",'w') as w:
    with open("data/messages/12302019.NASDAQ_ITCH50_AAPL_message.csv",'r') as f:
        rows = f.readlines()
        i = 1
        while i < len(rows):
            row = rows[i].split(",")
            if row[1] == 'A':
                w.write(",".join(['0',row[2],row[3],row[4],row[5]]))
            elif row[1] == 'D':
                w.write(",".join(['1',row[2]]))
            elif row[1] == 'R':
                w.write(",".join(['0',row[2],row[3],row[4],row[5]]))
            else:
                size = 0
                while True:
                    row = rows[i].split(",")
                    size += int(row[7])
                    try:
                        if rows[i+1].split(",")[1] in ['A','D','R']:
                            w.write(",".join(['0',row[2],row[3],str(size),row[5]]))
                            break
                        else:
                            i += 1
                    except:
                        w.write(",".join(['0',row[2],row[3],str(size),row[5]]))
                        break
            i += 1
            w.write("\n")


